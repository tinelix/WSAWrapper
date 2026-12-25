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

#include <windows.h>
#include <winsock.h>
#include <stdio.h>
#include <wsawrap.h>

#pragma comment(lib, "wsock32.lib");

#define WSAWRAP_BUFFER_LENGTH 4096

//char 					 hostent_char[MAXGETHOSTSTRUCT];
//struct sockaddr_in 		 addr;

WSAWRAPPER*				 stdwsa;



/* 
 *  2026-12-24: This code may be rewritten soon.
 */

int WINAPI DllMain(HINSTANCE hInst, DWORD fdReas, PVOID pvRes) {

	switch(fdReas) {

		case DLL_PROCESS_ATTACH:
			error_code = 0;

			// Checking if it's Win32s
			is_win32s = GetVersion() & 0x80000000 && (GetVersion() & 0xFF) == 3;

			debug = FALSE;
			
			if(!is_win32s) {
				OutputDebugString("\r\nWinsock Wrapper - Win32 DLL implementation"
				"\r\nCopyright © 2023 Dmitry Tretyakov (aka. Tinelix). Licensed under LGPLv2.1."
				"\r\nSource code: https://github.com/tinelix/WSAWrapper\r\n");
			}

			InitializeWinSock();
			break;

		case DLL_PROCESS_DETACH:
			CloseConnection();
			WSACleanup();

			if(!is_win32s) {
				OutputDebugString("\r\nWinsock Wrapper is shutting down...\r\n");
			}

			break;
	}
	
	return TRUE;
}

void wsawrap_debug(cbool value) {
	if(!is_win32s) {
		debug = value;
		if(debug == TRUE) {
			sprintf(debug_str, "\r\n[WSAWrapper] Debug Enabled");
				OutputDebugString(debug_str);
		}
	} else {
		MessageBox(NULL, "Direct DLL debugging is not possible in the current Windows version.", 
			"WSAWrapper", MB_ICONSTOP|MB_OK);
	}
}

cbool wsawrap_init() {
	WSADATA wsadata;

	if(FAILED(WSAStartup(MAKEWORD(1,1), &wsadata))) {
		if(!is_win32s) {
			sprintf(debug_str, "\r\n[WSAWrapper] Winsock initialization "
				"failed / Error Code: %d", WSAGetLastError());
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	if(!is_win32s) {
		sprintf(debug_str, "\r\n[WSAWrapper] Winsock 1.1+ initialized.");
		OutputDebugString(debug_str);
	}

	return TRUE;
}

cbool wsawrap_bind_hwnd(HWND hWnd, int message, int nStatus) {
	if(message != 0xAFFE) {
		int WSAAsync = WSAAsyncSelect(s, hWnd, 0xAFFF, nStatus);

		if(hWnd != NULL) {

			if(WSAAsync > 0 && debug) {
				error_code = WSAGetLastError();
				if(!is_win32s) {
					sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
						"failed / Error code: %d", error_code);
					OutputDebugString(debug_str);
				}
				return FALSE;
			}

			if(!is_win32s && debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialized.");
				OutputDebugString(debug_str);
			}

			return TRUE;
		} else {
			if(!is_win32s && debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
					"failed / hWnd is NULL");
				OutputDebugString(debug_str);
			}
			return FALSE;
		}
	} else {
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
				"failed / Invalid message code");
			OutputDebugString(debug_str);
		}
		return FALSE;
	}
}

cbool wsawrap_bind_hwnd(HWND hWnd) {

	int WSAAsync = WSAAsyncSelect(s, hWnd, 0xAFFF, FD_READ);

	if(hWnd != NULL) {

		if(WSAAsync > 0) {
			if(!is_win32s && debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
					"failed / Error Code: %d", WSAGetLastError());
				OutputDebugString(debug_str);
			}
			return wsawrap_bind_hwnd(hWnd, 0xE0001, FD_CLOSE);
		}

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialized.");
			OutputDebugString(debug_str);
		}

		return TRUE;
	} else {

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Async Messages initialization "
				"failed / hWnd is NULL");
			OutputDebugString(debug_str);
		}

		return FALSE;
	}
}

cbool wsawrap_get_wsa_error() {
	return error_code;
}

cbool wsawrap_create(char* address, int port) {
	error_code = 0;

	stats.packets_read = 0;
	stats.packets_sent = 0;
	stats.total_bytes_read = 0;
	stats.total_bytes_sent = 0;

	g_address = address;
	if(INVALID_SOCKET == (s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))) {
		error_code = WSAGetLastError();
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Socket initialization failed / Error Code: %d", error_code);
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	ZeroMemory(&addr, sizeof(addr));

	if(!is_win32s && debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Searching IP Address of %s:%d...", address, port);
		OutputDebugString(debug_str);
	}

	hostent = gethostbyname(address);
	addr.sin_family = AF_INET;

	if(hostent) {
		addr.sin_addr.S_un.S_addr = 
			inet_addr((char*)inet_ntoa(**(in_addr**)hostent->h_addr_list));
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] IP Address Found: %s:%d -> %s:%d", address, port, 
				(char*)inet_ntoa(**(in_addr**)hostent->h_addr_list), port);
			OutputDebugString(debug_str);
		}
	} else {
		error_code = WSAGetLastError();
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] IP Search failed / Error Code: %d", error_code);
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	addr.sin_port = htons(port);

	if(!is_win32s && debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Connecting to %s:%d...", address, port);
		OutputDebugString(debug_str);
	}

	if(SOCKET_ERROR == (connect(s, (sockaddr*)&addr, sizeof(addr)))) {
		error_code = WSAGetLastError();
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Connection failed / Error Code: %d", error_code);
			OutputDebugString(debug_str);
		}
		return FALSE;
	}

	if(!is_win32s && debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Successfully connected!");
		OutputDebugString(debug_str);
	}

	error_code = 0;
	return TRUE;
}

cbool wsawrap_create_async(
							char* address, int port, int part, int message, HWND hWnd
					 ) {

	if(part == 0) {
		g_address = address;
		g_port = port;
		PostMessage(hWnd, 0xAFFE, 0, 0);

		if(INVALID_SOCKET == (s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))) {
			error_code = WSAGetLastError();
			if(!is_win32s) {
				sprintf(debug_str, "\r\n[WSAWrapper] Socket initialization failed / "
					"Error Code: %d", error_code);
				OutputDebugString(debug_str);
			}
			return 0;
		}

		ZeroMemory(&addr, sizeof(addr));

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Searching IP Address of %s:%d...", address, port);
			OutputDebugString(debug_str);
		}

		WSAAsyncGetHostByName(hWnd, message, g_address, hostent_char, sizeof(hostent_char));
		return 2;
	} else {

		hostent = (struct hostent*)hostent_char;
		addr.sin_family = AF_INET;

		if(hostent) {
			addr.sin_addr.S_un.S_addr = inet_addr((char*)inet_ntoa(**(in_addr**)hostent->h_addr_list));
			if(!is_win32s && debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Redirecting: %s:%d -> %s:%d", g_address, g_port, 
				(char*)inet_ntoa(**(in_addr**)hostent->h_addr_list), g_port);
				OutputDebugString(debug_str);
			}
		} else {
			if(!is_win32s && debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] IP Search failed / Error Code: %d", WSAGetLastError());
				OutputDebugString(debug_str);
			}
			return 0;
		}

		addr.sin_port = htons(g_port);

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Connecting to %s:%d...", g_address, g_port);
			OutputDebugString(debug_str);
		}

		if(SOCKET_ERROR == (connect(s, (sockaddr*)&addr, sizeof(addr)))) {
			error_code = WSAGetLastError();
			if(!is_win32s && debug) {
				sprintf(debug_str, "\r\n[WSAWrapper] Connection failed / Error Code: %d", error_code);
				OutputDebugString(debug_str);
			}
			return 0;
		}

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Successfully connected!");
			OutputDebugString(debug_str);
		}

		return 1;
	}
}

cbool wsawrap_send_raw_in(char* buff) {
	if(!is_win32s && debug) {
		sprintf(debug_str, "\r\n[WSAWrapper] Sending data to %s... (%d bytes)", 
			g_address, strlen(buff));
		OutputDebugString(debug_str);
	}

	int length = send(s, buff, strlen(buff), 0);

	if(SOCKET_ERROR == length) {
		error_code = WSAGetLastError();
		if(error_code > 0) {				// workaround: check error code
			if(!is_win32s) {
				sprintf(debug_str, "\r\n[WSAWrapper] Send Data failed / Error Code: %d", error_code);
				OutputDebugString(debug_str);
			}
			return FALSE;
		} else {
			stats.packets_sent = stats.total_bytes_sent / BUFFER_LENGTH;
			stats.total_bytes_sent += strlen(buff);
			error_code = 0;
			return TRUE;
		}
	} else {
		stats.packets_sent = stats.total_bytes_sent / BUFFER_LENGTH;
		stats.total_bytes_sent += strlen(buff);
	}

	error_code = 0;
	return TRUE;
}


cbool CALLBACK wsawrap_get_raw_out(SOCKET s) {
	int length = 0;
	if(recv_buff == NULL)
		recv_buff = (char*)malloc(BUFFER_LENGTH * sizeof(char));

	length = recv(s, (char*)recv_buff, BUFFER_LENGTH, 0);

	if(SOCKET_ERROR != length) {
		stats.total_bytes_read += length;
		stats.packets_read = stats.total_bytes_read / BUFFER_LENGTH;
		recv_buff[length] = '\0';
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Receiving Data from %s... (%d bytes)", 
					g_address, length);
			OutputDebugString(debug_str);
		}
		return recv_buff;
	}

 	error_code = WSAGetLastError();

	if(error_code == 10035) {	// workaround: if it's non-blocking socket
		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Buffer Read error / "
						       " Error Code: %d", 
						       g_address, error_code
			);
			OutputDebugString(debug_str);
		}

		Sleep(200);

	} else if(error_code > 0) {			// workaround: check error code

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Connection with %s closed / "
							   " Error Code: %d", 
							   g_address, error_code
			);
			OutputDebugString(debug_str);
		}

		closesocket(s);							 

	} else {
		stats.bytes_read += length;
		stats.packets_read = stats.bytes_read / WSAWRAP_BUFFER_LENGTH;
		recv_buff[length] = '\0';

		if(!is_win32s && debug) {
			sprintf(debug_str, 
					"\r\n[WSAWrapper] Receiving Data from %s... (%d bytes)", 
					g_address, length);
			OutputDebugString(debug_str);
		}
	}
	

	return recv_buff;
}

cbool wsawrap_get_netstats(WSAWRAP_NETSTATS* stats) {
	return stats;
}

void wsawrap_close() {
	try {

		error_code = 0;
		closesocket(s);

		if(!is_win32s && debug) {
			sprintf(debug_str, "\r\n[WSAWrapper] Successfully closed!");
			OutputDebugString(debug_str);
		}

		if(recv_buff != NULL) {
			free(recv_buff);
			recv_buff = NULL;
		}
	} catch(...) {

	}
}



