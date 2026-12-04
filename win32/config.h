/*
   config.h for building ODR-DabMod with Visual Studio (MSVC).

   Replaces the config.h that ./configure generates on Linux. Values are
   taken from configure.ac. Only used on Windows (see CMakeLists.txt).

   Note: Created with AI assistance (Claude) - review before production use.

   This file is part of ODR-DabMod, licensed under the GNU General Public
   License version 3 or later. See COPYING for details.
 */
#ifndef ODR_DABMOD_WIN32_CONFIG_H
#define ODR_DABMOD_WIN32_CONFIG_H

/* ------------------------------------------------------------------ */
/* Package information (AC_INIT)                                       */
/* ------------------------------------------------------------------ */
#define PACKAGE           "odr-dabmod"
#define PACKAGE_NAME      "ODR-DabMod"
#define PACKAGE_TARNAME   "odr-dabmod"
#define PACKAGE_VERSION   "3.2.1"
#define PACKAGE_STRING    "ODR-DabMod 3.2.1"
#define VERSION           PACKAGE_VERSION

/* ------------------------------------------------------------------ */
/* Headers that exist with MSVC                                         */
/* (netinet/in.h, sys/time.h, unistd.h are only provided as             */
/* compatibility replacements, so they are not announced here)         */
/* ------------------------------------------------------------------ */
#define STDC_HEADERS      1
#define HAVE_FCNTL_H      1
#define HAVE_LIMITS_H     1
#define HAVE_MEMORY_H     1
#define HAVE_STDINT_H     1
#define HAVE_STDLIB_H     1
#define HAVE_STRING_H     1
#define HAVE_SYS_TIMEB_H  1

/* ------------------------------------------------------------------ */
/* Features                                                             */
/* ------------------------------------------------------------------ */

/* ZeroMQ output, ZeroMQ remote control and event publishing */
#ifndef ODR_DISABLE_ZEROMQ
#  define HAVE_ZEROMQ 1
#endif

/* SDR outputs - set by CMake options (ODR_WITH_SOAPYSDR, ...) via the
 * compiler command line, not here:
 *   HAVE_SOAPYSDR, HAVE_OUTPUT_UHD, HAVE_LIMESDR, HAVE_BLADERF
 * HAVE_DEXTER is Linux-only (PrecisionWave Dexter board, libiio). */

/* TRACE: very verbose per-block debug output (configure --enable-trace) */
/* #undef TRACE */

/* ------------------------------------------------------------------ */
/* Platform                                                             */
/* ------------------------------------------------------------------ */
/* prctl(PR_SET_NAME) does not exist; thread names are set with
 * SetThreadDescription() instead (see Utils.cpp). */
/* #undef HAVE_PRCTL */

/* Windows has no SIGPIPE, so neither is needed. */
/* #undef HAVE_MSG_NOSIGNAL */
/* #undef HAVE_SO_NOSIGPIPE */

#endif /* ODR_DABMOD_WIN32_CONFIG_H */
