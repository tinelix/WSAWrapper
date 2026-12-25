/*  
 *  Copyright © 2023, 2025, 2026 Dmitry Tretyakov (aka. Tinelix)
 *
 *  This program is free software: you can redistribute it and/or modify it under the terms of
 *  the GNU Lesser General Public License as published by the Free Software Foundation, either
 *  version 2.1 of the License, or (at your option) any later version.
 *  This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 *  without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *  See the GNU Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public License along with this
 *  program. If not, see https://www.gnu.org/licenses/.
 *
 *  Source code: https://github.com/tinelix/WSAWrapper
 */

#include <stdio.h>
#include <wsawrap.h>
#include <wsaconn.h>
#include <netstats.h>

#define WSAWRAP_BUFFER_LENGTH 4096


char 					 hostent_char[MAXGETHOSTSTRUCT];
char 					 debug_str[400]; 

WSAWRAPPER*   stdwsa;
WSAWRAP_CONN* stdwsa_conn;

/* 
 *  2026-12-25: This code rewritten	and not tested.
 */

int WINAPI DllMain(HINSTANCE hInst, DWORD fdReas, PVOID pvRes) {

	switch(fdReas) {

		case DLL_PROCESS_ATTACH:
			
			stdwsa = (WSAWRAPPER*)malloc(sizeof(WSAWRAPPER));

			stdwsa->error_code = 0;

			// Checking if it's Win32s
			stdwsa->is_win32s = GetVersion() & 0x80000000 && (GetVersion() & 0xFF) == 3;

			stdwsa->debug = FALSE;
			
			if(!stdwsa->is_win32s) {
				OutputDebugString("\r\nWinsock Wrapper - Win32 DLL implementation"
				"\r\nCopyright © 2023 Dmitry Tretyakov (aka. Tinelix). Licensed under LGPLv2.1."
				"\r\nSource code: https://github.com/tinelix/WSAWrapper\r\n");
			}

			wsawrap_init();
			
			break;

		case DLL_PROCESS_DETACH:
			wsawrap_close();
			wsawrap_free();
			WSACleanup();

			if(!stdwsa->is_win32s) {
				OutputDebugString("\r\nWinsock Wrapper is shutting down...\r\n");
			}

			break;
	}
	
	return TRUE;
}

void wsawrap_debug(cbool value) {

	if(stdwsa->is_win32s) {
		MessageBox(NULL, "Direct DLL debugging is not possible in the current Windows version.", 
			"WSAWrapper", MB_ICONSTOP|MB_OK);
		return;
	}

	stdwsa->debug = value;

	if(stdwsa->debug == ctrue) {
		sprintf(debug_str, "\r\n[WSAWrapper] Debugging Enabled");
				OutputDebugString(debug_str);
	} else {
		sprintf(debug_str, "\r\n[WSAWrapper] Debugging Disabled");
				OutputDebugString(debug_str);
	}
}

cbool wsawrap_init() {

	WSADATA wsadata;

	if(FAILED(WSAStartup(MAKEWORD(1,1), &wsadata))) {
		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Winsock initialization "
				"failed / Error Code: %d", WSAGetLastError());
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	if(stdwsa->debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Winsock 1.1+ initialized.");
		OutputDebugString(debug_str);
	}

	return TRUE;
}

cbool wsawrap_bind_hwnd(HWND hWnd, int message, int nStatus) {
	if(message != 0xAFFE) {
		int WSAAsync = WSAAsyncSelect(stdwsa_conn->sock, hWnd, 0xAFFF, nStatus);

		if(hWnd != NULL) {

			if(WSAAsync > 0 && stdwsa->debug) {
				stdwsa->error_code = WSAGetLastError();
				if(!stdwsa->is_win32s) {
					sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
						"failed / Error code: %d", stdwsa->error_code);
					OutputDebugString(debug_str);
				}
				return FALSE;
			}

			if(stdwsa->debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialized.");
				OutputDebugString(debug_str);
			}

			return TRUE;
		} else {
			if(stdwsa->debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
					"failed / hWnd is NULL");
				OutputDebugString(debug_str);
			}
			return FALSE;
		}
	} else {
		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
				"failed / Invalid message code");
			OutputDebugString(debug_str);
		}
		return FALSE;
	}
}

cbool wsawrap_bind_hwnd2(HWND hWnd) {

	int WSAAsync = WSAAsyncSelect(stdwsa_conn->sock, hWnd, 0xAFFF, FD_READ);

	if(hWnd != NULL) {

		if(WSAAsync > 0) {
			if(stdwsa->debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
					"failed / Error Code: %d", WSAGetLastError());
				OutputDebugString(debug_str);
			}
			return wsawrap_bind_hwnd(hWnd, 0xE0001, FD_CLOSE);
		}

		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialized.");
			OutputDebugString(debug_str);
		}

		return TRUE;
	} else {

		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
				"failed / hWnd is NULL");
			OutputDebugString(debug_str);
		}

		return FALSE;
	}
}

int wsawrap_get_wsa_error() {
	return stdwsa->error_code;
}

cbool wsawrap_create(char* address, int port) {

	stdwsa_conn = (WSAWRAP_CONN*)malloc(sizeof(WSAWRAP_CONN));

	stdwsa->error_code = 0;

	stdwsa_conn->stats->packets_read = 0;
	stdwsa_conn->stats->packets_sent = 0;
	stdwsa_conn->stats->bytes_read = 0;
	stdwsa_conn->stats->bytes_sent = 0;

	stdwsa_conn->address_s = address;

	if(INVALID_SOCKET == (stdwsa_conn->sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))) {

		stdwsa->error_code = WSAGetLastError();

		if(stdwsa->debug) {
			sprintf(debug_str, 
					"\r\n[WSAWrapper] Socket initialization failed / Error Code: %d", 
					stdwsa->error_code
			);
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	if(stdwsa->debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Searching IP Address of %s:%d...", address, port);
		OutputDebugString(debug_str);
	}

	stdwsa_conn->hostent = gethostbyname(address);
	stdwsa_conn->address.sin_family = AF_INET;

	if(stdwsa_conn->hostent) {

		sprintf(stdwsa_conn->ip_addr, "%s", (char*)inet_ntoa(
					**(struct in_addr**)stdwsa_conn->hostent->h_addr_list
				)
		);

		stdwsa_conn->address.sin_addr.S_un.S_addr = 
			inet_addr(stdwsa_conn->ip_addr);

		if(stdwsa->debug) {
			sprintf(debug_str, 
				"\r\n[WSAWrapper] IP Address Found: %s:%d -> %s:%d", 
				address, port, stdwsa_conn->ip_addr, port
			);
			OutputDebugString(debug_str);
		}

	} else {
		stdwsa->error_code = WSAGetLastError();
		if(stdwsa->debug) {
			sprintf(debug_str, 
					"\r\n[WSAWrapper] IP Search failed / Error Code: %d", 
					stdwsa_conn->error_code
			);
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	stdwsa_conn->address.sin_port = htons(port);

	if(stdwsa->debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Connecting to %s:%d...", address, port);
		OutputDebugString(debug_str);
	}

	if(SOCKET_ERROR == (connect(stdwsa_conn->sock, 
							(struct sockaddr*)&(stdwsa_conn->address), 
							sizeof(stdwsa_conn->address)
						))
	) {
		stdwsa_conn->error_code = WSAGetLastError();
		if(stdwsa->debug) {
			sprintf(
				debug_str, "\r\n[WSAWrapper] Connection failed / Error Code: %d", 
				stdwsa->error_code
			);
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	if(stdwsa->debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Successfully connected!");
		OutputDebugString(debug_str);
	}

	stdwsa->error_code = 0;
	return TRUE;
}

cbool wsawrap_create_async(
							char* address, int port, int part, int message, HWND hWnd
					 ) {

	if(part == 0) {
		stdwsa_conn->address_s = address;
		stdwsa_conn->port = port;
		PostMessage(hWnd, 0xAFFE, 0, 0);

		if(INVALID_SOCKET == (stdwsa_conn->sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))) {
			stdwsa->error_code = WSAGetLastError();
			if(stdwsa->debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Socket initialization failed / "
					"Error Code: %d", stdwsa->error_code);
				OutputDebugString(debug_str);
			}
			return 0;
		}

		ZeroMemory(&(stdwsa_conn->address), sizeof(stdwsa_conn->address));

		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Searching IP Address of %s:%d...", address, port);
			OutputDebugString(debug_str);
		}

		WSAAsyncGetHostByName(hWnd, message, stdwsa_conn->address_s, hostent_char, sizeof(hostent_char));
		return 2;
	} else {

		stdwsa_conn->hostent = (struct hostent*)hostent_char;
		stdwsa_conn->address.sin_family = AF_INET;

		if(stdwsa_conn->hostent) {

			sprintf(stdwsa_conn->ip_addr, "%s", (char*)inet_ntoa(
						**(struct in_addr**)stdwsa_conn->hostent->h_addr_list
					)
			);

			stdwsa_conn->address.sin_addr.S_un.S_addr = 
				inet_addr(stdwsa_conn->ip_addr);

			if(stdwsa->debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] IP Address Found: %s:%d -> %s:%d", address, port, 
					stdwsa_conn->ip_addr, port);
				OutputDebugString(debug_str);
			}

		} else {
			stdwsa->error_code = WSAGetLastError();
			if(stdwsa->debug) {
				sprintf(debug_str, 
						"\r\n[WSAWrapper] IP Search failed / Error Code: %d", 
						stdwsa_conn->error_code
				);
				OutputDebugString(debug_str);
			}
			return FALSE;
		}

		stdwsa_conn->address.sin_port = htons(port);

		if(stdwsa->debug) {
			sprintf(debug_str, 
					"\r\n[WSAWrapper] Connecting to %s:%d...", 
					stdwsa_conn->address_s, stdwsa_conn->port
			);
			OutputDebugString(debug_str);
		}

		if(SOCKET_ERROR == (connect(
								stdwsa_conn->sock, 
								(struct sockaddr*)&(stdwsa_conn->address), 
								sizeof(stdwsa_conn->address)
							))) {
			stdwsa->error_code = WSAGetLastError();
			if(stdwsa->debug) {
				sprintf(debug_str, 
						"\r\n[WSAWrapper] Connection failed / Error Code: %d", 
						stdwsa->error_code
				);
				OutputDebugString(debug_str);
			}
			return 0;
		}

		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Successfully connected!");
			OutputDebugString(debug_str);
		}

		return 1;
	}
}

cbool wsawrap_send_raw_in(char* buff) {

	int length = 0;
	
	if(stdwsa->debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Sending data to %s... (%d bytes)", 
			stdwsa_conn->address_s, strlen(buff));
		OutputDebugString(debug_str);
	}

	length = send(stdwsa_conn->sock, buff, strlen(buff), 0);

	if(SOCKET_ERROR == length) {
		stdwsa->error_code = WSAGetLastError();
		
		if(stdwsa->error_code > 0) {				// workaround: check error code
			if(stdwsa->debug) {
				sprintf(debug_str, 
						"\r\n[WSAWrapper] Send Data failed / Error Code: %d", 
						stdwsa->error_code
				);
				OutputDebugString(debug_str);
			}
			return FALSE;
		} else {
			stdwsa_conn->stats->packets_sent = 
					stdwsa_conn->stats->bytes_sent / WSAWRAP_BUFFER_LENGTH;
			stdwsa_conn->stats->bytes_sent += strlen(buff);
			stdwsa_conn->error_code = 0;
			return TRUE;
		}
	} else {
		stdwsa_conn->stats->packets_sent = 
			stdwsa_conn->stats->bytes_sent / WSAWRAP_BUFFER_LENGTH;
		stdwsa_conn->stats->bytes_sent += strlen(buff);
	}

	stdwsa_conn->error_code = 0;
	return TRUE;
}


cbool wsawrap_get_raw_out() {
	int length = 0;
	if(stdwsa_conn->recv_buff == NULL)
		stdwsa_conn->recv_buff = (char*)malloc(WSAWRAP_BUFFER_LENGTH * sizeof(char));

	length = recv(
		stdwsa_conn->sock, (char*)stdwsa_conn->recv_buff, WSAWRAP_BUFFER_LENGTH, 0
	);

	if(SOCKET_ERROR != length) {
		stdwsa_conn->stats->bytes_read += length;
		stdwsa_conn->stats->packets_read = 
			stdwsa_conn->stats->bytes_read / WSAWRAP_BUFFER_LENGTH;

		stdwsa_conn->recv_buff[length] = '\0';

		if(stdwsa->debug) {
			sprintf(
				debug_str, "\r\n[WSAWrapper] Receiving Data from %s... (%d bytes)", 
				stdwsa_conn->address, length
			);
			OutputDebugString(debug_str);
		}

		return ctrue;
	}

 	stdwsa->error_code = WSAGetLastError();

	if(stdwsa->error_code == 10035) {	// workaround: if it's non-blocking socket
		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Buffer Read error / "
						       " Error Code: %d", 
						       stdwsa_conn->address_s, stdwsa_conn->error_code
			);
			OutputDebugString(debug_str);
		}

		Sleep(200);

	} else if(stdwsa->error_code > 0) {			// workaround: check error code

		if(stdwsa->debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Connection with %s closed / "
							   " Error Code: %d", 
							   stdwsa_conn->address_s, stdwsa_conn->error_code
			);
			OutputDebugString(debug_str);
		}

		closesocket(stdwsa_conn->sock);							 

	} else {
		stdwsa_conn->stats->bytes_read += length;
		stdwsa_conn->stats->packets_read = 
			stdwsa_conn->stats->bytes_read / WSAWRAP_BUFFER_LENGTH;
		stdwsa_conn->recv_buff[length] = '\0';

		if(stdwsa->debug) {
			sprintf(debug_str, 
					"\r\n[WSAWrapper] Receiving Data from %s... (%d bytes)", 
					stdwsa_conn->address, length);
			OutputDebugString(debug_str);
		}
	}
	

	return ctrue;
}

cbool wsawrap_get_netstats(WSAWRAP_NETSTATS* stats) {
	return cfalse;
}

void wsawrap_close() {
	stdwsa->error_code = 0;
	closesocket(stdwsa_conn->sock);

	if(stdwsa->debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Successfully closed!");
		OutputDebugString(debug_str);
	}

	if(stdwsa_conn->recv_buff != NULL) {
		free(stdwsa_conn->recv_buff);
		stdwsa_conn->recv_buff = NULL;
	}

	if(stdwsa_conn->stats != NULL) {
		free(stdwsa_conn->stats);
		stdwsa_conn->stats = NULL;
	}

	if(stdwsa_conn != NULL) {
		free(stdwsa_conn);
		stdwsa_conn = NULL;
	}
}

void wsawrap_free() {
	if(stdwsa != NULL) {
		free(stdwsa);
		stdwsa = NULL;
	}		
}



