#ifndef _WSAWRAP_NETSTATS_H
#define _WSAWRAP_NETSTATS_H

typedef struct wsawrap_netstats {
	int packets_read;
	int packets_sent;
	int bytes_sent;
	int bytes_read;
} WSAWRAP_NETSTATS;

#endif
