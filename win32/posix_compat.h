/*
   Windows (MSVC) compatibility layer for ODR-DabMod.

   This header is force-included into every translation unit when building
   on Windows (see CMakeLists.txt, /FI). It provides the small set of POSIX
   types and functions that are used throughout the code base, without
   pulling <windows.h> into every file.

   Note: Created with AI assistance (Claude) - review before production use.
 */
/*
   This file is part of ODR-DabMod.

   ODR-DabMod is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as
   published by the Free Software Foundation, either version 3 of the
   License, or (at your option) any later version.

   ODR-DabMod is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with ODR-DabMod.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ODR_WIN32_POSIX_COMPAT_H
#define ODR_WIN32_POSIX_COMPAT_H

#ifdef _WIN32

/* MinGW provides gmtime_r/localtime_r only with this macro (MSVC: see below) */
#if defined(__MINGW32__) && !defined(_POSIX_THREAD_SAFE_FUNCTIONS)
#define _POSIX_THREAD_SAFE_FUNCTIONS 1
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ */
/* Types                                                              */
/* ------------------------------------------------------------------ */
#ifndef _SSIZE_T_DEFINED
typedef intptr_t ssize_t;
#define _SSIZE_T_DEFINED
#endif

/* ------------------------------------------------------------------ */
/* Time                                                               */
/* ------------------------------------------------------------------ */
#ifndef CLOCK_REALTIME
typedef int clockid_t;
#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
int clock_gettime(clockid_t clk_id, struct timespec *tp);
#endif

#if defined(_MSC_VER)
/* MSVC: gmtime_s/localtime_s take (result, time) and return errno_t */
static __inline struct tm *gmtime_r(const time_t *timep, struct tm *result)
{
    return gmtime_s(result, timep) == 0 ? result : NULL;
}

static __inline struct tm *localtime_r(const time_t *timep, struct tm *result)
{
    return localtime_s(result, timep) == 0 ? result : NULL;
}

#define timegm _mkgmtime

#define strcasecmp  _stricmp
#define strncasecmp _strnicmp
#endif /* _MSC_VER */

/* ------------------------------------------------------------------ */
/* system() result evaluation (glibc provides these via stdlib.h).     */
/* On Windows, system() returns the exit code directly, -1 on error.   */
/* ------------------------------------------------------------------ */
#ifndef WIFEXITED
#define WIFEXITED(status)   ((status) != -1)
#define WEXITSTATUS(status) (status)
#endif

/* ------------------------------------------------------------------ */
/* Environment                                                        */
/* ------------------------------------------------------------------ */
/* Note: on Windows, setting a variable to "" removes it. */
int setenv(const char *name, const char *value, int overwrite);
int unsetenv(const char *name);

/* ------------------------------------------------------------------ */
/* Error messages for the POSIX error codes used for sockets.          */
/* The MSVC CRT strerror() only knows codes 0..43.                      */
/* ------------------------------------------------------------------ */
const char *odr_strerror(int errnum);

/* ------------------------------------------------------------------ */
/* Sets environment variable `name` to "<directory of the .exe>\<relative_path>"*/
/* unless it is already set. Returns 1 if it was set, 0 otherwise.      */
/* Used to point SoapySDR to modules deployed next to odr-dabmod.exe.   */
/* ------------------------------------------------------------------ */
int odr_set_env_default_to_exe_relative(const char *name, const char *relative_path);

#ifdef __cplusplus
}
#endif

#endif /* _WIN32 */

#endif /* ODR_WIN32_POSIX_COMPAT_H */
