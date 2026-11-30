/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "rVNCd.h"
#include "RFB_Media.h"

enum {
	FT_DIR_REQUEST = 1, FT_DIR_PACKET, FT_DOWNLOAD, FT_HEADER, FT_DATA,
	FT_EOF, FT_ABORT, FT_UPLOAD, FT_ACCEPT, FT_COMMAND, FT_COMMAND_RESULT,
	FT_CHECKSUMS, FT_ACCESS = 14, FT_SESSION_END = 16
};

enum {
	FT_DIRECTORY = 1, FT_DRIVES_REQUEST = 2, FT_DRIVES = 3,
	FT_HEADER_SIZE = 12, FT_MAX_PACKET = RVNC_MEDIA_CHUNK + 1024,
	FT_MAX_QUEUED = 16, FT_MAX_CHECKSUMS = 4 * 1024 * 1024
};

struct UltraMessage {
	uint32_t length, size, high;
	uint8_t type, param;
	uint8_t data[];
};

struct RVNCUltraFile {
	char directory[RVNC_MEDIA_PATH];
	BPTR root, download;
	APTR listing;
	RVNCReceive upload;
	uint64_t remaining;
	int sending, permitted;
	uint8_t block[RVNC_MEDIA_CHUNK];
};

void RVNCUltraFileOpen(struct Config *cfg)
{
	char directory[RVNC_MEDIA_PATH];

	if (cfg->NetSend_ClientProtocol != VNCProtocol_38 ||
	    !cfg->cfg_Active_Settings.Password[0] ||
	    !Config_FeaturePath("RVNCD_SHARE_DIR", cfg->cfg_Active_Settings.ShareDir, directory))
		return;
#ifdef HAVE_ZLIB
	if (!IZ)
		return;
#else
	return;
#endif
	BPTR root = RVNCShareLock(directory);
	if (!root)
		return;
	struct RVNCUltraFile *transfer = mem_AllocClr(sizeof(*transfer));
	if (!transfer) {
		UnLock(root);
		return;
	}
	strcpy(transfer->directory, directory);
	transfer->root = root;
	cfg->cfg_UltraFile = transfer;
}

static void close_download(struct RVNCUltraFile *transfer)
{
	if (transfer->download)
		Close(transfer->download);
	transfer->download = 0;
	transfer->sending = 0;
}

static void close_listing(struct RVNCUltraFile *transfer)
{
	if (transfer->listing)
		ReleaseDirContext(transfer->listing);
	transfer->listing = NULL;
}

void RVNCUltraFileClose(struct Config *cfg)
{
	struct RVNCUltraFile *transfer = cfg->cfg_UltraFile;
	if (transfer) {
		close_download(transfer);
		close_listing(transfer);
		RVNCReceiveCancel(&transfer->upload);
		UnLock(transfer->root);
		mem_Free(transfer);
		cfg->cfg_UltraFile = NULL;
	}
	cfg->cfg_UltraFileQueued = 0;
}

S32 RVNCUltraFileRead(struct Config *cfg)
{
	uint8_t header[FT_HEADER_SIZE], high[4];

	if (Func_NetRead(cfg, header, sizeof(header), MSG_WAITALL) != sizeof(header))
		return TRUE;
	uint32_t length = RVNCMedia32(header + 8);
	uint32_t size = RVNCMedia32(header + 4);
	if (header[1] == FT_CHECKSUMS) {
		// Consume the optional delta checksums. Downloads always send full blocks.
		if (length > FT_MAX_CHECKSUMS)
			return TRUE;
		unsigned int capacity = cfg->NetRead_ReadBufferSize;
		while (length) {
			unsigned int chunk = length < capacity ? length : capacity;
			if (Func_NetRead(cfg, cfg->NetRead_ReadBuffer, chunk, MSG_WAITALL) != (int)chunk)
				return TRUE;
			length -= chunk;
		}
		return FALSE;
	}
	// A delta-copy packet carries its byte count in length and has no payload.
	uint32_t payload = header[1] == FT_DATA && size == 2 ? 0 : length;
	if (payload > FT_MAX_PACKET)
		return TRUE;
	struct UltraMessage *message = mem_Alloc(sizeof(*message) + payload);
	if (!message)
		return TRUE;
	message->length = payload;
	message->size = size;
	message->type = header[1];
	message->param = header[2]; // UltraVNC stores the parameter in little-endian order.
	message->high = 0;
	if (payload && Func_NetRead(cfg, message->data, payload, MSG_WAITALL) != (int)payload)
		goto failure;
	if (message->type == FT_UPLOAD) {
		if (Func_NetRead(cfg, high, sizeof(high), MSG_WAITALL) != sizeof(high))
			goto failure;
		message->high = RVNCMedia32(high);
	}

	while (cfg->cfg_ClientRunning && !cfg->NetRead_Exit && !cfg->cfg_ServerShutdown) {
		ObtainSemaphore(&cfg->Server_UpdateSema);
		if (cfg->cfg_UltraFileQueued < FT_MAX_QUEUED) {
			struct UpdateNode *node = List_RemHead(&cfg->Server_UpdateFree);
			if (!node)
				node = mem_AllocClr(sizeof(*node));
			if (node) {
				node->un_Type = UT_UltraFile;
				node->un_Buffer = message;
				List_AddTail(&cfg->Server_UpdateList, &node->un_Node);
				++cfg->cfg_UltraFileQueued;
			}
			ReleaseSemaphore(&cfg->Server_UpdateSema);
			if (node)
				return FALSE;
			break;
		}
		ReleaseSemaphore(&cfg->Server_UpdateSema);
		Delay(1);
	}

failure:
	mem_Free(message);
	return TRUE;
}

static enum UpdateStat send_message(struct Config *cfg, uint8_t type, uint8_t param,
	uint32_t size, const void *data, unsigned int length)
{
	uint8_t header[FT_HEADER_SIZE] = {RFB_ULTRA_FILE_TRANSFER, type, param};
	RVNCMediaPut32(header + 4, size);
	RVNCMediaPut32(header + 8, length);
	if (Func_NetSend(cfg, header, sizeof(header)) != sizeof(header) ||
	    (length && Func_NetSend(cfg, (void *)data, length) != (int)length))
		return US_Error;
	return US_Handled;
}

static int virtual_drive(const uint8_t *path, unsigned int length)
{
	return length >= 3 && (path[0] == 'C' || path[0] == 'c') &&
		path[1] == ':' && path[2] == '\\';
}

static int compatible_name(const uint8_t *name, unsigned int length)
{
	if (!RVNCShareName(name, length) || name[length - 1] == ' ' || name[length - 1] == '.' ||
	    (length >= 9 && !memcmp(name, "!UVNCDIR-", 9)))
		return 0;
	for (unsigned int i = 0; i < length; ++i)
		if (strchr("<>\"|?*,", name[i]))
			return 0;
	return 1;
}

static int local_path(struct RVNCUltraFile *transfer, const uint8_t *data,
	unsigned int length, char *path)
{
	char name[RVNC_MEDIA_NAME];
	if (!virtual_drive(data, length) || !compatible_name(data + 3, length - 3))
		return 0;
	memcpy(name, data + 3, length - 3);
	name[length - 3] = 0;
	return RVNCSharePath(path, transfer->directory, name);
}

static enum UpdateStat list_directory(struct Config *cfg, struct RVNCUltraFile *transfer,
	const struct UltraMessage *message)
{
	if (message->param == FT_DRIVES_REQUEST && !message->length)
		return send_message(cfg, FT_DIR_PACKET, FT_DRIVES, 0, "C:l\0", 5);
	if (message->param != FT_DIRECTORY)
		return send_message(cfg, FT_DIR_PACKET, 0, 0, NULL, 0);

	close_listing(transfer);
	if (message->length == 3 && virtual_drive(message->data, message->length))
		transfer->listing = ObtainDirContextTags(EX_LockInput, transfer->root,
			EX_DataFields, EXF_NAME | EXF_TYPE | EXF_SIZE | EXF_DATE, TAG_END);
	return send_message(cfg, FT_DIR_PACKET, FT_DIRECTORY, 0, message->data,
		transfer->listing ? message->length : 0);
}

static enum UpdateStat download(struct Config *cfg, struct RVNCUltraFile *transfer,
	const struct UltraMessage *message)
{
	uint64_t size = UINT64_MAX;
	char path[RVNC_MEDIA_PATH];

	if (!transfer->download && !transfer->upload.file &&
	    local_path(transfer, message->data, message->length, path)) {
		transfer->download = RVNCShareOpen(transfer->root, path);
		if (transfer->download) {
			int64_t length = GetFileSize(transfer->download);
			if (length < 0)
				close_download(transfer);
			else
				transfer->remaining = size = length;
		}
	}

	uint8_t high[4];
	RVNCMediaPut32(high, size >> 32);
	if (send_message(cfg, FT_HEADER, 0, size, message->data, message->length) == US_Error ||
	    Func_NetSend(cfg, high, sizeof(high)) != sizeof(high))
		return US_Error;
	return US_Handled;
}

static enum UpdateStat upload(struct Config *cfg, struct RVNCUltraFile *transfer,
	const struct UltraMessage *message)
{
	char path[RVNC_MEDIA_PATH];
	const uint8_t *stamp = memchr(message->data, ',', message->length);
	unsigned int length = stamp ? (unsigned int)(stamp - message->data) : message->length;
	int accepted = !transfer->download && !transfer->upload.file &&
		local_path(transfer, message->data, length, path) &&
		RVNCReceiveStart(&transfer->upload, path);
	if (accepted)
		transfer->remaining = (uint64_t)message->high << 32 | message->size;

	return send_message(cfg, FT_ACCEPT, 0, accepted ? 0 : UINT32_MAX,
		message->data, length);
}

static unsigned int unpack(struct RVNCUltraFile *transfer UNUSED,
	const struct UltraMessage *message UNUSED)
{
#ifdef HAVE_ZLIB
	z_stream stream = {0};
	if (message->size == 1 && IZ && InflateInit(&stream) == Z_OK) {
		stream.next_in = (uint8_t *)message->data;
		stream.avail_in = message->length;
		stream.next_out = transfer->block;
		stream.avail_out = sizeof(transfer->block);
		int status = Inflate(&stream, Z_FINISH);
		unsigned int length = status == Z_STREAM_END && !stream.avail_in ? stream.total_out : 0;
		InflateEnd(&stream);
		return length;
	}
#endif
	return 0;
}

enum UpdateStat RVNCUltraFileHandle(struct Config *cfg, struct UpdateNode *node)
{
	struct RVNCUltraFile *transfer = cfg->cfg_UltraFile;
	const struct UltraMessage *message = node->un_Buffer;

	if (message->type == FT_ACCESS || (message->type == FT_ABORT && message->param)) {
		if (transfer)
			transfer->permitted = 1;
		return send_message(cfg, FT_ACCESS, 0, transfer ? 1 : UINT32_MAX, NULL, 0);
	}
	if (!transfer || !transfer->permitted)
		return send_message(cfg, message->type == FT_ABORT ? FT_ABORT : FT_ACCESS,
			0, UINT32_MAX, NULL, 0);

	switch (message->type) {
		case FT_DIR_REQUEST:
			return list_directory(cfg, transfer, message);
		case FT_DOWNLOAD:
			return download(cfg, transfer, message);
		case FT_HEADER:
			if (transfer->download && !transfer->sending) {
				if (message->size == UINT32_MAX)
					close_download(transfer);
				else
					transfer->sending = 1;
			}
			break;
		case FT_UPLOAD:
			return upload(cfg, transfer, message);
		case FT_DATA:
			if (transfer->upload.file) {
				unsigned int length = message->size ? unpack(transfer, message) : message->length;
				const uint8_t *data = message->size ? transfer->block : message->data;
				if (length && length <= RVNC_MEDIA_CHUNK && length <= transfer->remaining &&
				    RVNCReceiveWrite(&transfer->upload, data, length)) {
					transfer->remaining -= length;
					break;
				}
				RVNCReceiveCancel(&transfer->upload);
				return send_message(cfg, FT_ABORT, 0, 0, NULL, 0);
			}
			break;
		case FT_EOF:
			if (transfer->upload.file &&
			    (transfer->remaining || !RVNCReceiveFinish(&transfer->upload))) {
				RVNCReceiveCancel(&transfer->upload);
				return send_message(cfg, FT_ABORT, 0, 0, NULL, 0);
			}
			break;
		case FT_SESSION_END:
			transfer->permitted = 0;
			/* fall through */
		case FT_ABORT:
			close_download(transfer);
			close_listing(transfer);
			RVNCReceiveCancel(&transfer->upload);
			break;
		case FT_COMMAND: {
			static const uint8_t replies[] = {0, 4, 5, 6, 7, 9, 8};
			uint8_t param = message->param < sizeof(replies) ? replies[message->param] : 0;
			return send_message(cfg, FT_COMMAND_RESULT, param, UINT32_MAX,
				message->data, param ? message->length : 0);
		}
	}
	return US_Handled;
}

static void put_le32(uint8_t *data, uint32_t value)
{
	data[0] = value;
	data[1] = value >> 8;
	data[2] = value >> 16;
	data[3] = value >> 24;
}

enum UpdateStat RVNCUltraFilePoll(struct Config *cfg)
{
	struct RVNCUltraFile *transfer = cfg->cfg_UltraFile;
	if (!transfer)
		return US_Wait;

	if (transfer->listing) {
		struct ExamineData *entry = ExamineDir(transfer->listing);
		if (!entry) {
			close_listing(transfer);
			return send_message(cfg, FT_DIR_PACKET, 0, 0, NULL, 0);
		}
		unsigned int length = strlen(entry->Name);
		if (!EXD_IS_LINK(entry) && EXD_IS_FILE(entry) &&
		    compatible_name((const uint8_t *)entry->Name, length)) {
			// WIN32_FIND_DATAA prefix, followed by the filename.
			uint8_t item[44 + RVNC_MEDIA_NAME] = {0x80};
			// FILETIME uses 100 ns units from 1601, while the Amiga epoch is 1978.
			uint64_t seconds = 11896934400ULL + (uint64_t)entry->Date.ds_Days * 86400 +
				entry->Date.ds_Minute * 60;
			uint64_t timestamp = seconds * 10000000 + entry->Date.ds_Tick * 200000ULL;
			put_le32(item + 20, timestamp);
			put_le32(item + 24, timestamp >> 32);
			put_le32(item + 28, (uint64_t)entry->FileSize >> 32);
			put_le32(item + 32, entry->FileSize);
			memcpy(item + 44, entry->Name, length);
			return send_message(cfg, FT_DIR_PACKET, FT_DIRECTORY, 0, item, 44 + length);
		}
		return US_Handled;
	}

	if (transfer->sending) {
		unsigned int length = transfer->remaining < sizeof(transfer->block)
			? transfer->remaining : sizeof(transfer->block);
		if (length) {
			int count = Read(transfer->download, transfer->block, length);
			if (count > 0) {
				transfer->remaining -= count;
				return send_message(cfg, FT_DATA, 0, 0, transfer->block, count);
			}
		}
		uint8_t result = transfer->remaining ? FT_ABORT : FT_EOF;
		close_download(transfer);
		return send_message(cfg, result, 0, 0, NULL, 0);
	}
	return US_Wait;
}
