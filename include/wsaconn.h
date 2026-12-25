#ifndef _WSAWRAP_WSACONN_H
#define _WSAWRAP_WSACONN_H

#include <stdio.h>
#include <winsock.h>

#include "netstats.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _wsawrap_conn {
 	
 	#ifdef WSAWRAPPER_LIB
		SOCKET              sock;
		struct hostent*     hostent;
		struct sockaddr_in  address;
		char* 				recv_buff;
	#else
		void* sock;
		void* hostent;
		void* address;
		void* recv_buff;
	#endif

	char* address_s;
	char  ip_addr[40];
	int   port;
	int   error_code;
	WSAWRAP_NETSTATS* stats;

} WSAWRAP_CONN;

#ifdef __cplusplus
}
#endif

#endif
