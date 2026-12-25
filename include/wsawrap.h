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


#ifndef _WSAWRAP_WSAWRAP_H
#define _WSAWRAP_WSAWRAP_H

#define EXPORT extern "C" __declspec (dllexport)

#include <stdio.h>
#include <windows.h>
#include "utils/c_exts.h"
#include "wsaconn.h"
#include "netstats.h"

typedef struct wsawsapper {
	int error_code;
	cbool is_win32s;
	cbool debug;
	int active_conns;
} WSAWRAPPER;

#ifdef WSAWRAP_LIB
	extern WSAWRAPPER stdwsa;
#else
	#ifdef WIN32
		__declspec(dllimport) WSAWRAPPER* stdwsa;
	#endif
#endif

void   wsawrap_debug(cbool value);
cbool  wsawrap_init();
cbool  wsawrap_bind_hwnd(HWND hWnd, int message, int nStatus);
cbool  wsawrap_bind_hwnd2(HWND hWnd);
int    wsawrap_get_wsa_error();

cbool  wsawrap_create(char* address, int port);
int    wsawrap_create_async(
			char* address, int port, 
			int part, int message, 
			HWND hWnd
	   );

cbool  wsawrap_send_raw_in(char* buff);
cbool  wsawrap_get_raw_out();
int    wsawrap_get_netstats(WSAWRAP_NETSTATS* stats);
void   wsawrap_close();
void   wsawrap_free();

#endif
