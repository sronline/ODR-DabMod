# Building ODR-DabMod on Windows with Visual Studio 2026

> Note: The Windows port and this document were created with AI assistance
> (Claude). Review before production use. The port is intended for testing.

The Linux build (autotools: `./bootstrap.sh && ./configure && make`) is
unchanged. On Windows, ODR-DabMod is built with CMake and the dependencies
(FFTW, ZeroMQ) come from vcpkg.

## Requirements

- Visual Studio 2026 with the workload **Desktop development with C++**.
  In the Visual Studio Installer, make sure these components are selected:
  - *C++ CMake tools for Windows*
  - *vcpkg package manager*
  - a current *Windows 11 SDK*
- Git (vcpkg uses it to download its package definitions).
- An internet connection for the first build (vcpkg downloads and compiles
  FFTW and ZeroMQ; this takes several minutes once, afterwards it is cached).

## Build in Visual Studio

1. Run `vcpkg integrate install` once in the *Developer PowerShell*
   (Tools → Command Line → Developer PowerShell).
2. **File → Open → Folder…** and select the ODR-DabMod folder
   (the one containing `CMakeLists.txt`).
3. Visual Studio reads `CMakePresets.json`. Choose the configuration
   **x64 Release** (or **x64 Debug**) in the toolbar.
4. The first CMake configure step installs the dependencies listed in
   `vcpkg.json`. Watch the *Output* window (CMake).
5. **Build → Build All**.

The program is written to `out\build\x64-release\odr-dabmod.exe`. The
required DLLs (FFTW, ZeroMQ) are copied next to it automatically.

## Build on the command line

In the *Developer PowerShell for VS 2026*:

```powershell
cmake --preset x64-release
cmake --build --preset x64-release
```

If CMake reports that `VCPKG_ROOT` is not set, set it to the vcpkg that ships
with Visual Studio or to your own vcpkg clone, for example:

```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
```

## Options

| CMake option        | Default | Meaning                                         |
|---------------------|---------|-------------------------------------------------|
| `ODR_WITH_ZEROMQ`   | ON      | ZeroMQ output, ZeroMQ remote control and events |
| `ODR_WITH_SOAPYSDR` | OFF     | SoapySDR output (experimental, untested)        |
| `ODR_WITH_HACKRF`   | OFF     | HackRF via SoapySDR (implies `ODR_WITH_SOAPYSDR`) |
| `ODR_TRACE`         | OFF     | very verbose trace output of all blocks         |

The preset **x64 Release + SoapySDR** enables SoapySDR; vcpkg then installs
it as well. The device-specific SoapySDR modules (driver plugins) must be
installed separately, except for the HackRF (see below).

## HackRF

The preset **x64 Release + SoapySDR + HackRF** builds everything needed for a
HackRF One in one go:

- vcpkg builds SoapySDR, libhackrf and the SoapyHackRF module. libhackrf and
  SoapyHackRF are not in the vcpkg registry; their port files are in
  `vcpkg-ports/` and are registered in `vcpkg-configuration.json`.
- After building, `cmake/DeploySoapyModules.cmake` copies the module to
  `SoapySDR\modules0.8\` next to `odr-dabmod.exe`, together with
  `hackrf.dll`, `libusb-1.0.dll` and `pthreadVC3.dll`.
- At startup, ODR-DabMod points SoapySDR to that folder, unless the
  environment variable `SOAPY_SDR_PLUGIN_PATH` is already set.

The first build takes longer, because vcpkg also downloads and compiles
libusb, pthreads, libhackrf and SoapyHackRF (sources from GitHub).

Before the first use:

1. Connect the HackRF. With current firmware Windows installs the WinUSB driver
   automatically. If the device shows up without a driver in Device Manager,
   install WinUSB with [Zadig](https://zadig.akeo.ie/)
   (Options → List All Devices → HackRF One → WinUSB).
2. Configure the output:

   ```ini
   [modulator]
   rate=2048000

   [output]
   output=soapysdr

   [soapyoutput]
   device=driver=hackrf
   ; the HackRF has no settable master clock
   master_clock_rate=0
   ; TX gain range 0..61 dB (VGA 0..47 + AMP 14), start low
   txgain=20
   channel=5C
   ```

Transmitting on DAB frequencies requires a licence. For tests, connect the
HackRF to a receiver by cable through an attenuator instead of an antenna.

The UHD (Ettus USRP), LimeSDR, BladeRF and Dexter outputs are not part of the
Windows build.

## Running

```powershell
.\odr-dabmod.exe -C config.ini
.\odr-dabmod.exe -f output.iq -m 1 input.eti
```

Differences to Linux:

- `/dev/stdin`, `/dev/stdout` and `-` are accepted as file names and map to
  the console streams in binary mode.
- Options must come **before** the input file name (POSIX `getopt`
  behaviour, no GNU argument reordering).
- `log.syslog = 1` writes to the Windows Event Log (Application log, source
  "ODR-DabMod"). The Event Viewer shows a note about a missing event
  description; the message text is shown anyway.
- Ctrl+C (and Ctrl+Break) stop the modulator.
- The real-time priority setting uses `SetThreadPriority` instead of
  `SCHED_RR`.
- The startup check command (`startupcheck`) is executed by `cmd.exe`.
- On first use of a network port, the Windows Firewall may ask for permission.

## What was changed for Windows

New files:

| File                        | Purpose                                                       |
|-----------------------------|---------------------------------------------------------------|
| `CMakeLists.txt`            | Windows build                                                 |
| `CMakePresets.json`         | Visual Studio configurations (x64 Debug/Release)              |
| `vcpkg.json`                | dependencies: fftw3, zeromq (soapysdr optional)               |
| `win32/config.h`            | replaces the config.h generated by `./configure`             |
| `win32/posix_compat.h/.cpp` | POSIX functions missing on Windows (force-included)           |
| `win32/include/…`           | replacements for `unistd.h`, `sys/socket.h`, `netinet/in.h`, `netinet/tcp.h`, `arpa/inet.h`, `netdb.h`, `poll.h`, `sys/time.h`, `syslog.h` |
| `src/AlignedAlloc.h`        | portable aligned allocation (`posix_memalign` replacement)    |
| `vcpkg-configuration.json`  | registers the overlay ports in `vcpkg-ports/`                 |
| `vcpkg-ports/hackrf`, `vcpkg-ports/soapyhackrf` | vcpkg ports for libhackrf and SoapyHackRF |
| `cmake/DeploySoapyModules.cmake` | copies SoapySDR modules and their DLLs next to the exe   |

Changes to existing files (all marked with "Windows port" comments; the
behaviour on Linux stays the same, apart from `src/Resampler.cpp`, which now
allocates the window with `fftwf_malloc` to match the existing `fftwf_free`):

- `lib/Socket.cpp/.h`: Winsock support (`closesocket`, `ioctlsocket`,
  `WSAGetLastError`, `recvfrom` instead of `recvmsg`/`IP_PKTINFO`, `ip_mreq`,
  `SOCKET` type).
- `src/Eti.h`, `lib/edi/eti.hpp`: struct packing via `#pragma pack`;
  16-bit bitfield storage for the MNSC time structs (MSVC would otherwise make
  them 4 bytes); `static_assert` on all struct sizes.
- `lib/fec/decode_rs.h`: fixed-size arrays instead of variable-length arrays.
- `src/Buffer.cpp`, `src/FrequencyInterleaver.cpp`, `src/Resampler.cpp`:
  aligned allocation that works with MSVC (matched allocate/free).
- `src/InputFileReader.cpp`, `src/OutputFile.cpp`: binary file mode,
  stdin/stdout handling.
- `src/DabMod.cpp`: `signal()` instead of `sigaction()`, UTC time zone.
- `src/Utils.cpp`: thread priority and thread names via the Win32 API.
- `src/PcDebug.h`, `src/TimestampDecoder.cpp`, `src/output/UHD.cpp`,
  `src/output/USRPTime.cpp`: ISO C variadic macros.
- `src/output/SDRDevice.h`, `src/ConfigParser.cpp`: `IGNORE` macro clash with
  `winbase.h`.
- `src/output/Soapy.cpp`: default SoapySDR module path next to the executable.
- `src/InputReader.h`, `src/output/SDR.cpp`, `lib/crc.h`: include fixes.
- `src/GainControl.cpp`: standard `FLT_MAX`/`FLT_MIN` instead of the GCC-only
  `__FLT_MAX__`/`__FLT_MIN__`.
- `src/DifferentialModulator.cpp`: no `#if` inside a macro argument list.

## Performance note

MSVC does not define `__SSE__`, so `FIRFilter` and `GainControl` use their
portable (non-SSE) code paths. FFTW, which does most of the computing work,
is unaffected.

## Test status

- Compiled and linked for Windows x64 with the MinGW-w64 cross compiler
  (GCC 13), using the MSVC-equivalent code paths (no SSE).
- The Linux autotools build still compiles with these changes.
- All sources were checked for missing standard library includes with
  libc++ in strict mode.
- The HackRF ports (`vcpkg-ports/`) were built with vcpkg for the MinGW
  triplet, and the CMake build with `ODR_WITH_HACKRF` deploys the module and
  its DLLs as described. The MSVC triplet (x64-windows) was not tested.
- **Not yet done:** a build with MSVC itself and a run on Windows.
