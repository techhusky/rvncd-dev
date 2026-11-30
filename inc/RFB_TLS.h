/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef RVNC_RFB_TLS_H
#define RVNC_RFB_TLS_H

struct RVNCTLS;
struct SocketIFace;

struct RVNCTLS *RVNCTLSOpen(struct SocketIFace *socket, int fd,
	const char *expectedIP, const char *ca, const char *cert, const char *key);
int RVNCTLSRandom(struct RVNCTLS *tls, unsigned char *out, unsigned int length);
void RVNCTLSClose(struct RVNCTLS *tls);
int RVNCTLSRead(struct RVNCTLS *tls, struct SocketIFace *socket, int fd,
	void *data, int length, int flags);
int RVNCTLSWrite(struct RVNCTLS *tls, struct SocketIFace *socket, int fd,
	const void *data, int length);
int RVNCTLSPending(struct RVNCTLS *tls);
void RVNCTLSLeaveReader(struct RVNCTLS *tls);

#endif
