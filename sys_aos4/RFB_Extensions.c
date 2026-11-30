/* SPDX-License-Identifier: GPL-3.0-or-later */

#include "rVNCd.h"
#include "RFB_Media.h"

struct MediaMessage {
	uint8_t op;
	uint32_t length;
	uint8_t data[RVNC_MEDIA_CHUNK];
};

struct RVNCServerMedia {
	char directory[RVNC_MEDIA_PATH];
	APTR listing;
	BPTR root, download;
	RVNCReceive upload;
	RVNCAudio *capture, *output;
	unsigned int features, offered, directional, reliable, drops;
	int playing;
	uint8_t buffer[RVNC_MEDIA_CHUNK];
};

static int send_message(struct Config *cfg, unsigned int op, const void *data, unsigned int length)
{
	uint8_t header[8] = {RVNC_MEDIA_MESSAGE, op};
	RVNCMediaPut32(header + 4, length);
	return Func_NetSend(cfg, header, sizeof(header)) != sizeof(header) ||
		(length && Func_NetSend(cfg, (void *)data, length) != (int)length);
}

static int status(struct Config *cfg, unsigned int op, int ok)
{
	uint8_t data[] = {op, ok != 0};
	return send_message(cfg, RVNC_STATUS, data, sizeof(data));
}

void RVNCServerMediaClose(struct Config *cfg)
{
	struct RVNCServerMedia *media = cfg->cfg_Media;
	if (!media)
		return;
	if (media->download)
		Close(media->download);
	if (media->listing)
		ReleaseDirContext(media->listing);
	if (media->root)
		UnLock(media->root);
	RVNCReceiveCancel(&media->upload);
	RVNCAudioClose(media->capture);
	RVNCAudioClose(media->output);
	mem_Free(media);
	cfg->cfg_Media = NULL;
	cfg->cfg_MediaQueued = 0;
	cfg->cfg_MediaAudioDrops = 0;
	cfg->cfg_MediaRequested = 0;
}

int RVNCServerMediaOffer(struct Config *cfg)
{
	if (!(cfg->cfg_MediaRequested & 1) || cfg->cfg_Media || cfg->NetSend_ClientProtocol != VNCProtocol_38)
		return 0;
	struct RVNCServerMedia *media = mem_AllocClr(sizeof(*media));
	if (!media)
		return 0;
	cfg->cfg_Media = media;
	Config_FeaturePath("RVNCD_SHARE_DIR", cfg->cfg_Active_Settings.ShareDir, media->directory);
	if (cfg->cfg_Active_Settings.Password[0])
		media->root = RVNCShareLock(media->directory);
	if (media->root)
		media->features |= RVNC_SHARE;
	if (Config_FeatureFlag("RVNCD_AUDIO_SEND", cfg->cfg_Active_Settings.AudioSend))
		media->features |= RVNC_CAPTURE;
	if (Config_FeatureFlag("RVNCD_AUDIO_RECEIVE", cfg->cfg_Active_Settings.AudioReceive))
		media->features |= RVNC_PLAYBACK;
	if (!media->features)
		return 0;

	uint8_t rect[20] = {0, 0, 0, 1};
	RVNCMediaPut32(rect + 12, RVNC_MEDIA_ENCODING);
	media->directional = (cfg->cfg_MediaRequested & 2) != 0;
	media->reliable = media->directional && (cfg->cfg_MediaRequested & 4);
	rect[16] = RVNC_MEDIA_VERSION + media->directional + media->reliable;
	rect[17] = media->features;
	media->offered = 1;
	return Func_NetSend(cfg, rect, sizeof(rect)) == sizeof(rect) ? 1 : -1;
}

S32 RVNCServerMediaRead(struct Config *cfg)
{
	uint8_t header[8];
	if (!cfg->cfg_Media || !cfg->cfg_Media->offered ||
	    Func_NetRead(cfg, header, sizeof(header), MSG_WAITALL) != sizeof(header))
		return TRUE;
	uint32_t length = RVNCMedia32(header + 4);
	if (header[2] || header[3] || length > RVNC_MEDIA_CHUNK)
		return TRUE;
	struct MediaMessage *message = mem_Alloc(offsetof(struct MediaMessage, data) + length);
	if (!message)
		return TRUE;
	message->op = header[1];
	message->length = length;
	if (length && Func_NetRead(cfg, message->data, length, MSG_WAITALL) != (int)length) {
		mem_Free(message);
		return TRUE;
	}
	ObtainSemaphore(&cfg->Server_UpdateSema);
	struct UpdateNode *node = NULL;
	int dropAudio = message->op == RVNC_AUDIO && cfg->cfg_MediaQueued >= 8;
	int reportDrop = dropAudio && (cfg->cfg_MediaAudioDrops++ % 32) == 0;
	if (!dropAudio && cfg->cfg_MediaQueued < 16) {
		node = List_RemHead(&cfg->Server_UpdateFree);
		if (!node)
			node = mem_AllocClr(sizeof(*node));
	}
	if (node) {
		node->un_Type = UT_Media;
		node->un_Buffer = message;
		List_AddTail(&cfg->Server_UpdateList, &node->un_Node);
		++cfg->cfg_MediaQueued;
	}
	ReleaseSemaphore(&cfg->Server_UpdateSema);
	if (reportDrop)
		Log_PrintF(cfg, LOGTYPE_Warning, "Audio receive queue overrun");
	if (!node)
		mem_Free(message);
	return !node && !dropAudio;
}

static int file_request(struct Config *cfg, unsigned int op, const uint8_t *data, unsigned int n)
{
	struct RVNCServerMedia *media = cfg->cfg_Media;
	if (!(media->features & RVNC_SHARE))
		return status(cfg, op, 0);
	switch (op) {
		case RVNC_GET_CANCEL:
			if (!media->reliable || n)
				return 1;
			if (media->download) {
				Close(media->download);
				media->download = 0;
			}
			return status(cfg, op, 1);
		case RVNC_LIST:
			if (n || media->listing)
				return status(cfg, op, 0);
			media->listing = ObtainDirContextTags(EX_LockInput, media->root,
				EX_DataFields, EXF_TYPE | EXF_NAME, TAG_END);
			return media->listing ? 0 : status(cfg, op, 0);
		case RVNC_GET:
		case RVNC_PUT: {
			char name[RVNC_MEDIA_NAME], path[RVNC_MEDIA_PATH];
			if (!RVNCShareName(data, n))
				return status(cfg, op, 0);
			memcpy(name, data, n);
			name[n] = 0;
			if (!RVNCSharePath(path, media->directory, name))
				return status(cfg, op, 0);
			if (op == RVNC_PUT)
				return status(cfg, op, RVNCReceiveStart(&media->upload, path));
			if (media->download)
				return status(cfg, op, 0);
			media->download = RVNCShareOpen(media->root, path);
			return status(cfg, op, media->download != 0);
		}
		case RVNC_FILE_DATA:
			if (RVNCReceiveWrite(&media->upload, data, n))
				return status(cfg, op, 1);
			RVNCReceiveCancel(&media->upload);
			return status(cfg, RVNC_FILE_END, 0);
		case RVNC_FILE_END:
			if (!n)
				return status(cfg, op, RVNCReceiveFinish(&media->upload));
			RVNCReceiveCancel(&media->upload);
			return status(cfg, op, 0);
	}
	return 1;
}

static int audio_status(struct Config *cfg, struct RVNCServerMedia *media, unsigned int oldOp, int reply)
{
	uint8_t active = (media->capture ? RVNC_CAPTURE : 0) |
		(media->playing > 0 ? RVNC_PLAYBACK : 0);
	if (media->directional)
		return send_message(cfg, media->reliable && reply ? RVNC_AUDIO_REPLY : RVNC_AUDIO_STATE, &active, 1);
	return status(cfg, oldOp, oldOp == RVNC_AUDIO_START && active);
}

enum UpdateStat RVNCServerMediaHandle(struct Config *cfg, struct UpdateNode *node)
{
	struct RVNCServerMedia *media = cfg->cfg_Media;
	const struct MediaMessage *message = node->un_Buffer;
	const uint8_t *data = message->data;
	unsigned int n = message->length;
	int failed;
	if (message->op == RVNC_AUDIO_START) {
		if (n != 1)
			return US_Error;
		if ((data[0] & RVNC_CAPTURE) && (media->features & RVNC_CAPTURE)) {
			if (!media->capture)
				media->capture = RVNCAudioOpen(1, 0, 0);
		} else {
			RVNCAudioClose(media->capture);
			media->capture = NULL;
		}
		if ((data[0] & RVNC_PLAYBACK) && (media->features & RVNC_PLAYBACK))
			media->playing = 1;
		else {
			RVNCAudioClose(media->output);
			media->output = NULL;
			media->playing = -1;
		}
		failed = audio_status(cfg, media, RVNC_AUDIO_START, 1);
	} else if (message->op == RVNC_AUDIO_STOP && media->directional) {
		if (n != 1 || (data[0] & ~(RVNC_CAPTURE | RVNC_PLAYBACK)))
			return US_Error;
		if (data[0] & RVNC_CAPTURE) {
			RVNCAudioClose(media->capture);
			media->capture = NULL;
		}
		if (data[0] & RVNC_PLAYBACK) {
			RVNCAudioClose(media->output);
			media->output = NULL;
			media->playing = -1;
		}
		failed = audio_status(cfg, media, RVNC_AUDIO_START, 1);
	} else if (message->op == RVNC_AUDIO) {
		if (!media->playing || n < 10)
			return US_Error;
		if (media->playing < 0)
			return US_Okay;
		if (!media->output)
			media->output = RVNCAudioOpen(0, RVNCMedia32(data), RVNCMedia32(data + 4));
		int played = RVNCAudioPlay(media->output, data, n);
		if (!played && RVNCAudioFallback(&media->output))
			played = RVNCAudioPlay(media->output, data, n);
		failed = 0;
		if (played == 2 && (media->drops++ % 32) == 0)
			Log_PrintF(cfg, LOGTYPE_Warning, "Audio playback overrun");
		if (!played) {
			RVNCAudioClose(media->output);
			media->output = NULL;
			media->playing = -1;
			failed = audio_status(cfg, media, RVNC_AUDIO, 0);
		}

	} else {
		failed = file_request(cfg, message->op, data, n);
	}
	return failed ? US_Error : US_Okay;
}

int RVNCServerMediaPoll(struct Config *cfg)
{
	struct RVNCServerMedia *media = cfg->cfg_Media;
	if (!media)
		return 0;
	if (media->output && !RVNCAudioPump(media->output) && !RVNCAudioFallback(&media->output)) {
		RVNCAudioClose(media->output);
		media->output = NULL;
		media->playing = -1;
		if (audio_status(cfg, media, RVNC_AUDIO, 0))
			return 1;
	}
	unsigned int size = RVNCAudioRead(media->capture, media->buffer);
	if (size && send_message(cfg, RVNC_AUDIO, media->buffer, size))
		return 1;
	if (RVNCAudioFailed(media->capture) && !RVNCAudioFallback(&media->capture)) {
		RVNCAudioClose(media->capture);
		media->capture = NULL;
		Log_PrintF(cfg, LOGTYPE_Error, "Audio capture stopped");
		if (audio_status(cfg, media, RVNC_AUDIO_START, 0))
			return 1;
	}
	if (media->listing) {
		struct ExamineData *entry = ExamineDir(media->listing);
		if (entry) {
			if (!EXD_IS_LINK(entry) && EXD_IS_FILE(entry) &&
			    RVNCShareName((const uint8_t *)entry->Name, strlen(entry->Name)) &&
			    send_message(cfg, RVNC_ENTRY, entry->Name, strlen(entry->Name)))
				return 1;
		} else {
			int done = IoErr() == ERROR_NO_MORE_ENTRIES;
			ReleaseDirContext(media->listing);
			media->listing = NULL;
			if (status(cfg, RVNC_LIST, done))
				return 1;
		}
	}
	if (media->download) {
		int n = Read(media->download, media->buffer, sizeof(media->buffer));
		if (n > 0)
			return send_message(cfg, RVNC_FILE_DATA, media->buffer, n);
		Close(media->download);
		media->download = 0;
		return send_message(cfg, RVNC_FILE_END, n < 0 ? "\1" : "\0", 1);
	}
	return 0;
}
