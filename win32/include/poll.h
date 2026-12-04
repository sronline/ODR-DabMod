/*
   Windows (MSVC) replacement for <poll.h> - ODR-DabMod compatibility layer.

   Maps poll() to WSAPoll(). Works on sockets only (not on files, pipes or
   console handles), which is all ODR-DabMod uses it for.

   Note: Created with AI assistance (Claude) - review before production use.

   This file is part of ODR-DabMod, licensed under the GNU General Public
   License version 3 or later. See COPYING for details.
 */
#pragma once
#include "win32_sockets.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long nfds_t;

static __inline int poll(struct pollfd *fds, nfds_t nfds, int timeout)
{
    int rc;

    /* poll(NULL, 0, ms) is a common sleep idiom; WSAPoll rejects nfds == 0 */
    if (nfds == 0) {
        Sleep(timeout < 0 ? INFINITE : (DWORD)timeout);
        return 0;
    }

    rc = WSAPoll(fds, (ULONG)nfds, timeout);
    if (rc == SOCKET_ERROR) {
        odr_update_errno_from_wsa();
        return -1;
    }
    return rc;
}

#ifdef __cplusplus
}
#endif
