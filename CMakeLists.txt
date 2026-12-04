# CMake build of ODR-DabMod for Windows with Visual Studio (MSVC) and vcpkg.
#
# On Linux keep using the autotools build (./bootstrap.sh, ./configure, make).
# See doc/windows-build.md for instructions.
#
# Note: Created with AI assistance (Claude) - review before production use.
#
# This file is part of ODR-DabMod, licensed under the GNU General Public
# License version 3 or later. See COPYING for details.

cmake_minimum_required(VERSION 3.25)

# ----------------------------------------------------------------------------
# Options (must come before project() so vcpkg sees the manifest features)
# ----------------------------------------------------------------------------
option(ODR_WITH_ZEROMQ   "ZeroMQ output, ZeroMQ remote control and events" ON)
option(ODR_WITH_SOAPYSDR "SoapySDR output (experimental on Windows)"       OFF)
option(ODR_WITH_HACKRF   "HackRF via SoapySDR: builds libhackrf and the SoapyHackRF module (implies ODR_WITH_SOAPYSDR)" OFF)
option(ODR_TRACE         "Very verbose per-block trace output"              OFF)

if(ODR_WITH_HACKRF AND NOT ODR_WITH_SOAPYSDR)
    set(ODR_WITH_SOAPYSDR ON CACHE BOOL "SoapySDR output (experimental on Windows)" FORCE)
endif()

if(ODR_WITH_SOAPYSDR)
    list(APPEND VCPKG_MANIFEST_FEATURES "soapysdr")
endif()
if(ODR_WITH_HACKRF)
    # libhackrf and SoapyHackRF come from the overlay ports in vcpkg-ports/
    # (registered in vcpkg-configuration.json)
    list(APPEND VCPKG_MANIFEST_FEATURES "hackrf")
endif()

project(odr-dabmod VERSION 3.2.1 LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR
        "This CMake build is meant for Windows. On Linux use the autotools "
        "build: ./bootstrap.sh && ./configure && make")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------------
# Dependencies (provided by vcpkg, see vcpkg.json)
# ----------------------------------------------------------------------------
find_package(FFTW3f CONFIG REQUIRED)

if(ODR_WITH_ZEROMQ)
    find_package(ZeroMQ CONFIG REQUIRED)
endif()

if(ODR_WITH_SOAPYSDR)
    find_package(SoapySDR CONFIG REQUIRED)
endif()

# ----------------------------------------------------------------------------
# Sources (same list as Makefile.am)
# ----------------------------------------------------------------------------
set(ODR_SOURCES
    src/DabMod.cpp
    src/DabModulator.cpp
    src/Buffer.cpp
    src/CharsetTools.cpp
    src/ConfigParser.cpp
    src/ModPlugin.cpp
    src/EtiReader.cpp
    src/Eti.cpp
    src/Events.cpp
    src/FigParser.cpp
    src/FicSource.cpp
    src/PuncturingRule.cpp
    src/PuncturingEncoder.cpp
    src/SubchannelSource.cpp
    src/Flowgraph.cpp
    src/OutputMemory.cpp
    src/OutputZeroMQ.cpp
    src/TimestampDecoder.cpp
    src/InputFileReader.cpp
    src/InputMemory.cpp
    src/InputTcpReader.cpp
    src/OutputFile.cpp
    src/FrameMultiplexer.cpp
    src/PrbsGenerator.cpp
    src/BlockPartitioner.cpp
    src/SignalMultiplexer.cpp
    src/ConvEncoder.cpp
    src/TimeInterleaver.cpp
    src/FormatConverter.cpp
    src/Utils.cpp
    src/FIRFilter.cpp
    src/MemlessPoly.cpp
    src/GainControl.cpp
    src/output/Feedback.cpp
    src/output/SDR.cpp
    src/output/Dexter.cpp
    src/output/Soapy.cpp
    src/output/UHD.cpp
    src/output/USRPTime.cpp
    src/output/Lime.cpp
    src/output/BladeRF.cpp
    src/PhaseReference.cpp
    src/QpskSymbolMapper.cpp
    src/FrequencyInterleaver.cpp
    src/DifferentialModulator.cpp
    src/NullSymbol.cpp
    src/CicEqualizer.cpp
    src/OfdmGenerator.cpp
    src/GuardIntervalInserter.cpp
    src/Resampler.cpp
    src/PAPRStats.cpp
    src/TII.cpp
    lib/RemoteControl.cpp
    lib/Log.cpp
    lib/Json.cpp
    lib/Globals.cpp
    lib/crc.c
    lib/Socket.cpp
    lib/fec/decode_rs_char.c
    lib/fec/encode_rs_char.c
    lib/fec/init_rs_char.c
    lib/edi/common.cpp
    lib/edi/eti.cpp
    lib/edi/ETIDecoder.cpp
    lib/edi/PFT.cpp
    kiss/kfc.c
    kiss/kiss_fft.c
    kiss/kiss_fftnd.c
    kiss/kiss_fftndr.c
    kiss/kiss_fftr.c
    # Windows compatibility layer
    win32/posix_compat.cpp
)

add_executable(odr-dabmod ${ODR_SOURCES})

# ----------------------------------------------------------------------------
# Include directories. win32/include provides replacements for POSIX headers
# (unistd.h, sys/socket.h, poll.h, syslog.h, ...); win32/ holds config.h.
# ----------------------------------------------------------------------------
target_include_directories(odr-dabmod PRIVATE
    win32/include
    win32
    src
    lib
    kiss
    .                               # for fpm/ (automake adds -I$(srcdir) too)
)

target_compile_definitions(odr-dabmod PRIVATE
    HAVE_CONFIG_H
    FIXED_POINT=16                  # kiss_fft configuration, as in Makefile.am
    _WIN32_WINNT=0x0A00             # Windows 10 API level
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    NOGDI
    _USE_MATH_DEFINES               # M_PI
    _CRT_SECURE_NO_WARNINGS
    _CRT_NONSTDC_NO_DEPRECATE
    _WINSOCK_DEPRECATED_NO_WARNINGS
    _SILENCE_CXX20_ATOMIC_INIT_DEPRECATION_WARNING
    _SILENCE_NONFLOATING_COMPLEX_DEPRECATION_WARNING  # std::complex<fpm::fixed>
)

if(NOT ODR_WITH_ZEROMQ)
    target_compile_definitions(odr-dabmod PRIVATE ODR_DISABLE_ZEROMQ)
endif()
if(ODR_WITH_SOAPYSDR)
    target_compile_definitions(odr-dabmod PRIVATE HAVE_SOAPYSDR=1)
endif()
if(ODR_TRACE)
    target_compile_definitions(odr-dabmod PRIVATE TRACE=1)
endif()

# Version from git, like Makefile.am (GITVERSION)
find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" describe --dirty
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE ODR_GITVERSION
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(ODR_GITVERSION)
        target_compile_definitions(odr-dabmod PRIVATE GITVERSION="${ODR_GITVERSION}")
    endif()
endif()

# ----------------------------------------------------------------------------
# Compiler options
# ----------------------------------------------------------------------------
if(MSVC)
    target_compile_options(odr-dabmod PRIVATE
        /utf-8                      # sources contain UTF-8 characters
        /permissive-                # standard conformance (and/or/not keywords)
        /Zc:__cplusplus
        /Zc:preprocessor            # standard-conforming preprocessor
        /bigobj
        /W3
        /wd4244 /wd4267             # size_t/double -> int conversion warnings
        /wd4068                     # unknown #pragma GCC ...
        "/FI${CMAKE_SOURCE_DIR}/win32/posix_compat.h"
    )
else()
    # MinGW (not the primary target)
    target_compile_options(odr-dabmod PRIVATE
        "-include${CMAKE_SOURCE_DIR}/win32/posix_compat.h")
endif()

# ----------------------------------------------------------------------------
# Libraries
# ----------------------------------------------------------------------------
target_link_libraries(odr-dabmod PRIVATE FFTW3::fftw3f ws2_32 advapi32)

if(ODR_WITH_ZEROMQ)
    if(TARGET libzmq)
        target_link_libraries(odr-dabmod PRIVATE libzmq)
    else()
        target_link_libraries(odr-dabmod PRIVATE libzmq-static)
    endif()
endif()
if(ODR_WITH_SOAPYSDR)
    target_link_libraries(odr-dabmod PRIVATE SoapySDR)
endif()

# SoapySDR modules (e.g. SoapyHackRF) are plugins loaded at runtime. Copy them
# and the DLLs they depend on next to the executable; ODR-DabMod points
# SoapySDR to <exe dir>\SoapySDR\modules<ABI> (see src/output/Soapy.cpp).
if(ODR_WITH_SOAPYSDR AND DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
    set(_odr_vcpkg_dir "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
    add_custom_command(TARGET odr-dabmod POST_BUILD
        COMMAND "${CMAKE_COMMAND}"
            "-DINSTALLED_DIR=$<IF:$<CONFIG:Debug>,${_odr_vcpkg_dir}/debug,${_odr_vcpkg_dir}>"
            "-DDEST_DIR=$<TARGET_FILE_DIR:odr-dabmod>"
            -P "${CMAKE_SOURCE_DIR}/cmake/DeploySoapyModules.cmake"
        COMMENT "Deploying SoapySDR modules"
        VERBATIM)
endif()

if(MSVC)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT odr-dabmod)
endif()

install(TARGETS odr-dabmod RUNTIME DESTINATION bin)
