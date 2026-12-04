/*
   Windows (MSVC) compatibility layer for ODR-DabMod: BSD socket headers.

   Included by the replacement headers sys/socket.h, netinet/in.h,
   netinet/tcp.h, arpa/inet.h, netdb.h, poll.h and sys/time.h.

   Note: Created with AI assistance (Claude) - review before production use.

   This file is part of ODR-DabMod, licensed under the GNU General Public
   License version 3 or later. See COPYING for details.
 */

#ifndef ODR_WIN32_SOCKETS_H
#define ODR_WIN32_SOCKETS_H

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#  define NOMINMAX
#endif

#include <winsock2.h>   /* must come before windows.h */
#include <ws2tcpip.h>
#include <mstcpip.h>
#include <stdint.h>
#include <errno.h>

#include "posix_compat.h"

/* winbase.h defines IGNORE, which clashes with Output::IGNORE */
#ifdef IGNORE
#  undef IGNORE
#endif

#ifdef _MSC_VER
#  pragma comment(lib, "Ws2_32.lib")
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t in_addr_t;
typedef uint16_t in_port_t;

/* inet_aton does not exist on Windows; 1 = success, 0 = failure */
static __inline int inet_aton(const char *cp, struct in_addr *inp)
{
    return inet_pton(AF_INET, cp, inp) == 1 ? 1 : 0;
}

/* Linux option level name for TCP */
#ifndef SOL_TCP
#  define SOL_TCP IPPROTO_TCP
#endif

/* TCP keepalive options, available since Windows 10 1709
 * (values from ws2ipdef.h, in case the SDK headers lack them) */
#ifndef TCP_KEEPIDLE
#  define TCP_KEEPIDLE  3
#endif
#ifndef TCP_KEEPCNT
#  define TCP_KEEPCNT   16
#endif
#ifndef TCP_KEEPINTVL
#  define TCP_KEEPINTVL 17
#endif

/* Translate a WSAGetLastError() code into a POSIX errno value. */
int odr_wsa_to_errno(int wsa_error);

/* Store the last Winsock error in errno, so that existing POSIX error
 * handling (errno == EINTR, strerror(errno), ...) keeps working. */
static __inline void odr_update_errno_from_wsa(void)
{
    errno = odr_wsa_to_errno(WSAGetLastError());
}

#ifdef __cplusplus
}
#endif

#endif /* ODR_WIN32_SOCKETS_H */
