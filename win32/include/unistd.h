/*
   Windows (MSVC) replacement for <unistd.h> - ODR-DabMod compatibility
   layer. Only the parts used by ODR-DabMod are provided.

   The CRT already declares read/write/close/... (POSIX names, enabled
   warning-free by _CRT_NONSTDC_NO_DEPRECATE). Note that these do NOT work
   on sockets; socket code uses closesocket()/recv()/send() instead.

   Note: Created with AI assistance (Claude) - review before production use.

   This file is part of ODR-DabMod, licensed under the GNU General Public
   License version 3 or later. See COPYING for details.
 */
#pragma once

#include "posix_compat.h"
#include <io.h>
#include <process.h>
#include <direct.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef STDIN_FILENO
#  define STDIN_FILENO  0
#  define STDOUT_FILENO 1
#  define STDERR_FILENO 2
#endif

#ifndef F_OK
#  define F_OK 0
#  define W_OK 2
#  define R_OK 4
#  define X_OK R_OK   /* Windows has no execute permission bit */
#endif

/* Sleeping */
unsigned int sleep(unsigned int seconds);
int usleep(unsigned int usec);

/* POSIX getopt (no GNU argument permutation: option parsing stops at the
 * first non-option argument, as on BSD/macOS). */
extern char *optarg;
extern int optind;
extern int opterr;
extern int optopt;
int getopt(int argc, char *const argv[], const char *optstring);

#ifdef __cplusplus
}
#endif
