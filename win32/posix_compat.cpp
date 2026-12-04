/*
   Windows (MSVC) compatibility layer for ODR-DabMod: implementations of
   the POSIX functions declared in posix_compat.h and win32/include/.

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

#ifdef _WIN32

#include "posix_compat.h"
#include "win32_sockets.h"   /* includes winsock2.h before windows.h */
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <cerrno>
#include <ctime>
#include <mutex>
#include <string>

#include <unistd.h>
#include <syslog.h>
#include <sys/time.h>

#pragma comment(lib, "Advapi32.lib")   /* RegisterEventSource, ReportEvent */

/* ------------------------------------------------------------------ */
/* Winsock initialisation                                              */
/* ------------------------------------------------------------------ */
namespace {
struct WinsockInit {
    WinsockInit()
    {
        WSADATA wsa_data;
        const int ret = WSAStartup(MAKEWORD(2, 2), &wsa_data);
        if (ret != 0) {
            fprintf(stderr, "WSAStartup failed: %d\n", ret);
        }
    }
    /* No WSACleanup(): sockets may still be in use by other static
     * objects during shutdown; the OS releases everything at exit. */
};

WinsockInit winsock_init_instance;
}

extern "C" {

/* ------------------------------------------------------------------ */
/* Socket errors                                                       */
/* ------------------------------------------------------------------ */
int odr_wsa_to_errno(int wsa_error)
{
    switch (wsa_error) {
        case 0:                     return 0;
        case WSAEINTR:              return EINTR;
        case WSAEBADF:              return EBADF;
        case WSAEACCES:             return EACCES;
        case WSAEFAULT:             return EFAULT;
        case WSAEINVAL:             return EINVAL;
        case WSAEMFILE:             return EMFILE;
        case WSAEWOULDBLOCK:        return EWOULDBLOCK;
        case WSAEINPROGRESS:        return EINPROGRESS;
        case WSAEALREADY:           return EALREADY;
        case WSAENOTSOCK:           return ENOTSOCK;
        case WSAEDESTADDRREQ:       return EDESTADDRREQ;
        case WSAEMSGSIZE:           return EMSGSIZE;
        case WSAEPROTOTYPE:         return EPROTOTYPE;
        case WSAENOPROTOOPT:        return ENOPROTOOPT;
        case WSAEPROTONOSUPPORT:    return EPROTONOSUPPORT;
        case WSAEOPNOTSUPP:         return EOPNOTSUPP;
        case WSAEAFNOSUPPORT:       return EAFNOSUPPORT;
        case WSAEADDRINUSE:         return EADDRINUSE;
        case WSAEADDRNOTAVAIL:      return EADDRNOTAVAIL;
        case WSAENETDOWN:           return ENETDOWN;
        case WSAENETUNREACH:        return ENETUNREACH;
        case WSAENETRESET:          return ENETRESET;
        case WSAECONNABORTED:       return ECONNABORTED;
        case WSAECONNRESET:         return ECONNRESET;
        case WSAENOBUFS:            return ENOBUFS;
        case WSAEISCONN:            return EISCONN;
        case WSAENOTCONN:           return ENOTCONN;
        case WSAETIMEDOUT:          return ETIMEDOUT;
        case WSAECONNREFUSED:       return ECONNREFUSED;
        case WSAELOOP:              return ELOOP;
        case WSAENAMETOOLONG:       return ENAMETOOLONG;
        case WSAEHOSTUNREACH:       return EHOSTUNREACH;
        default:                    return EIO;
    }
}

const char *odr_strerror(int errnum)
{
    /* Texts for the POSIX supplement codes (100+) that the MSVC CRT
     * strerror() reports as "Unknown error". */
    switch (errnum) {
        case EWOULDBLOCK:       return "Operation would block";
        case EINPROGRESS:       return "Operation now in progress";
        case EALREADY:          return "Operation already in progress";
        case ENOTSOCK:          return "Socket operation on non-socket";
        case EDESTADDRREQ:      return "Destination address required";
        case EMSGSIZE:          return "Message too long";
        case EPROTOTYPE:        return "Protocol wrong type for socket";
        case ENOPROTOOPT:       return "Protocol not available";
        case EPROTONOSUPPORT:   return "Protocol not supported";
        case EOPNOTSUPP:        return "Operation not supported";
        case EAFNOSUPPORT:      return "Address family not supported by protocol";
        case EADDRINUSE:        return "Address already in use";
        case EADDRNOTAVAIL:     return "Cannot assign requested address";
        case ENETDOWN:          return "Network is down";
        case ENETUNREACH:       return "Network is unreachable";
        case ENETRESET:         return "Network dropped connection on reset";
        case ECONNABORTED:      return "Software caused connection abort";
        case ECONNRESET:        return "Connection reset by peer";
        case ENOBUFS:           return "No buffer space available";
        case EISCONN:           return "Transport endpoint is already connected";
        case ENOTCONN:          return "Transport endpoint is not connected";
        case ETIMEDOUT:         return "Connection timed out";
        case ECONNREFUSED:      return "Connection refused";
        case EHOSTUNREACH:      return "No route to host";
        default:                return strerror(errnum);
    }
}

/* ------------------------------------------------------------------ */
/* Time                                                                */
/* ------------------------------------------------------------------ */
int clock_gettime(clockid_t clk_id, struct timespec *tp)
{
    if (tp == nullptr) {
        errno = EFAULT;
        return -1;
    }

    if (clk_id == CLOCK_REALTIME) {
        /* 100-ns intervals between 1601-01-01 and 1970-01-01 */
        constexpr unsigned long long EPOCH_DIFF_100NS = 116444736000000000ULL;
        FILETIME ft;
        ULARGE_INTEGER t;
        GetSystemTimePreciseAsFileTime(&ft);
        t.LowPart  = ft.dwLowDateTime;
        t.HighPart = ft.dwHighDateTime;
        t.QuadPart -= EPOCH_DIFF_100NS;
        tp->tv_sec  = (time_t)(t.QuadPart / 10000000ULL);
        tp->tv_nsec = (long)((t.QuadPart % 10000000ULL) * 100ULL);
        return 0;
    }

    if (clk_id == CLOCK_MONOTONIC) {
        static LARGE_INTEGER freq = {};
        LARGE_INTEGER count;
        if (freq.QuadPart == 0) {
            QueryPerformanceFrequency(&freq);
        }
        QueryPerformanceCounter(&count);
        tp->tv_sec  = (time_t)(count.QuadPart / freq.QuadPart);
        tp->tv_nsec = (long)((count.QuadPart % freq.QuadPart) * 1000000000LL / freq.QuadPart);
        return 0;
    }

    errno = EINVAL;
    return -1;
}

int gettimeofday(struct timeval *tv, struct timezone *tz)
{
    (void)tz;
    if (tv) {
        /* 100-ns intervals between 1601-01-01 and 1970-01-01 */
        constexpr unsigned long long EPOCH_DIFF_100NS = 116444736000000000ULL;
        FILETIME ft;
        ULARGE_INTEGER t;
        GetSystemTimePreciseAsFileTime(&ft);
        t.LowPart  = ft.dwLowDateTime;
        t.HighPart = ft.dwHighDateTime;
        t.QuadPart -= EPOCH_DIFF_100NS;
        tv->tv_sec  = (long)(t.QuadPart / 10000000ULL);
        tv->tv_usec = (long)((t.QuadPart % 10000000ULL) / 10ULL);
    }
    return 0;
}

unsigned int sleep(unsigned int seconds)
{
    Sleep(seconds * 1000u);
    return 0;
}

int usleep(unsigned int usec)
{
    /* Resolution is limited by the system timer (1 ms .. 15.6 ms) */
    Sleep((usec + 999u) / 1000u);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Environment                                                         */
/* ------------------------------------------------------------------ */
int setenv(const char *name, const char *value, int overwrite)
{
    if (name == nullptr || *name == '\0' || strchr(name, '=') != nullptr) {
        errno = EINVAL;
        return -1;
    }
    if (!overwrite && getenv(name) != nullptr) {
        return 0;
    }
    return _putenv_s(name, value ? value : "") == 0 ? 0 : -1;
}

int unsetenv(const char *name)
{
    return setenv(name, "", 1);
}

static std::wstring utf8_to_wide(const char *s)
{
    const int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    if (len <= 0) {
        return std::wstring();
    }
    std::wstring result(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s, -1, result.data(), len);
    result.resize(len - 1);  /* drop terminating NUL */
    return result;
}

int odr_set_env_default_to_exe_relative(const char *name, const char *relative_path)
{
    if (name == nullptr || relative_path == nullptr) {
        return 0;
    }

    const std::wstring wname = utf8_to_wide(name);
    if (wname.empty() || GetEnvironmentVariableW(wname.c_str(), nullptr, 0) != 0) {
        return 0;   /* already set by the user */
    }

    std::wstring exe_path(MAX_PATH, L'\0');
    DWORD len = 0;
    for (;;) {
        len = GetModuleFileNameW(nullptr, exe_path.data(), (DWORD)exe_path.size());
        if (len == 0) {
            return 0;
        }
        if (len < exe_path.size()) {
            break;
        }
        exe_path.resize(exe_path.size() * 2);   /* path was truncated */
    }
    exe_path.resize(len);

    const size_t slash = exe_path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) {
        return 0;
    }

    const std::wstring value = exe_path.substr(0, slash + 1) + utf8_to_wide(relative_path);
    return SetEnvironmentVariableW(wname.c_str(), value.c_str()) ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* getopt (POSIX behaviour, no argument permutation)                    */
/* ------------------------------------------------------------------ */
char *optarg = nullptr;
int optind = 1;
int opterr = 1;
int optopt = 0;

static int getopt_pos = 1;  /* position inside the current argv element */

int getopt(int argc, char *const argv[], const char *optstring)
{
    optarg = nullptr;

    if (optind <= 0) {
        /* allow re-initialisation like glibc */
        optind = 1;
        getopt_pos = 1;
    }

    if (optind >= argc || argv[optind] == nullptr) {
        return -1;
    }

    char *arg = argv[optind];

    if (getopt_pos == 1) {
        if (arg[0] != '-' || arg[1] == '\0') {
            return -1;              /* first non-option argument */
        }
        if (strcmp(arg, "--") == 0) {
            optind++;
            return -1;              /* end of options */
        }
    }

    const bool colon_mode = (optstring[0] == ':');
    const char c = arg[getopt_pos];
    const char *spec = (c != ':') ? strchr(optstring, c) : nullptr;

    if (spec == nullptr) {
        optopt = c;
        if (opterr && !colon_mode) {
            fprintf(stderr, "%s: invalid option -- '%c'\n", argv[0], c);
        }
        if (arg[++getopt_pos] == '\0') {
            optind++;
            getopt_pos = 1;
        }
        return '?';
    }

    if (spec[1] == ':') {
        /* option takes an argument */
        if (arg[getopt_pos + 1] != '\0') {
            optarg = &arg[getopt_pos + 1];   /* -ovalue */
        }
        else if (optind + 1 < argc) {
            optarg = argv[++optind];         /* -o value */
        }
        else {
            optopt = c;
            optind++;
            getopt_pos = 1;
            if (opterr && !colon_mode) {
                fprintf(stderr, "%s: option requires an argument -- '%c'\n", argv[0], c);
            }
            return colon_mode ? ':' : '?';
        }
        optind++;
        getopt_pos = 1;
        return c;
    }

    /* option without argument, possibly grouped (-abc) */
    if (arg[++getopt_pos] == '\0') {
        optind++;
        getopt_pos = 1;
    }
    return c;
}

/* ------------------------------------------------------------------ */
/* syslog -> Windows Event Log                                          */
/* ------------------------------------------------------------------ */
static std::mutex syslog_mutex;
static HANDLE syslog_handle = nullptr;

void openlog(const char *ident, int option, int facility)
{
    (void)option;
    (void)facility;
    std::lock_guard<std::mutex> lock(syslog_mutex);
    if (syslog_handle) {
        DeregisterEventSource(syslog_handle);
    }
    syslog_handle = RegisterEventSourceA(nullptr, ident ? ident : "ODR-DabMod");
}

void vsyslog(int priority, const char *format, va_list ap)
{
    char buf[2048];
    vsnprintf(buf, sizeof(buf), format, ap);

    const int pri = priority & 0x07;
    WORD type;
    if (pri <= LOG_ERR) {
        type = EVENTLOG_ERROR_TYPE;
    }
    else if (pri == LOG_WARNING) {
        type = EVENTLOG_WARNING_TYPE;
    }
    else {
        type = EVENTLOG_INFORMATION_TYPE;
    }

    std::lock_guard<std::mutex> lock(syslog_mutex);
    if (syslog_handle == nullptr) {
        syslog_handle = RegisterEventSourceA(nullptr, "ODR-DabMod");
    }
    if (syslog_handle) {
        const char *strings[1] = { buf };
        ReportEventA(syslog_handle, type, 0, 1000 + pri, nullptr, 1, 0, strings, nullptr);
    }

    OutputDebugStringA(buf);
    OutputDebugStringA("\n");
}

void syslog(int priority, const char *format, ...)
{
    va_list ap;
    va_start(ap, format);
    vsyslog(priority, format, ap);
    va_end(ap);
}

void closelog(void)
{
    std::lock_guard<std::mutex> lock(syslog_mutex);
    if (syslog_handle) {
        DeregisterEventSource(syslog_handle);
        syslog_handle = nullptr;
    }
}

} /* extern "C" */

#endif /* _WIN32 */
