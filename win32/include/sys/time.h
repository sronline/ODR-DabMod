/*
   Windows (MSVC) replacement for <sys/time.h> - ODR-DabMod compatibility
   layer. struct timeval comes from winsock2.h.

   Note: Created with AI assistance (Claude) - review before production use.

   This file is part of ODR-DabMod, licensed under the GNU General Public
   License version 3 or later. See COPYING for details.
 */
#pragma once
#include "../win32_sockets.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __MINGW32__   /* MinGW already defines it */
struct timezone {
    int tz_minuteswest;
    int tz_dsttime;
};
#endif

/* Wall-clock time in microseconds resolution; tz is ignored. */
int gettimeofday(struct timeval *tv, struct timezone *tz);

#ifdef __cplusplus
}
#endif
