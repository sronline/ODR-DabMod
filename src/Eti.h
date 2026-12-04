/*
   Copyright (C) 2005, 2006, 2007, 2008, 2009, 2010 Her Majesty the
   Queen in Right of Canada (Communications Research Center Canada)

   Includes modifications for which no copyright is claimed
   2012, Matthias P. Braendli, matthias.braendli@mpb.li

   Windows/MSVC port modifications, 2026 (see doc/windows-build.md).
   Note: Modifications created with AI assistance (Claude) - review
   before production use.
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

#ifndef ETI_H
#define ETI_H

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <stdint.h>

/* Windows port: MSVC has no __attribute__((packed)); all structs below are
 * packed with #pragma pack, which MSVC, GCC and Clang understand. */
#if defined(_MSC_VER)
#   define PACKED
#else
#   define PACKED __attribute__ ((packed))
#endif

#pragma pack(push, 1)

#include <time.h>

//definitions des structures des champs du ETI(NI, G703)


struct eti_SYNC {
    uint32_t ERR:8;
    uint32_t FSYNC:24;
} PACKED;


struct eti_FC {
    uint32_t FCT:8;
    uint32_t NST:7;
    uint32_t FICF:1;
    uint32_t FL_high:3;
    uint32_t MID:2;
    uint32_t FP:3;
    uint32_t FL_low:8;
    uint16_t getFrameLength();
    void setFrameLength(uint16_t length);
} PACKED;


struct eti_STC {
    uint32_t startAddress_high:2;
    uint32_t SCID:6;
    uint32_t startAddress_low:8;
    uint32_t STL_high:2;
    uint32_t TPL:6;
    uint32_t STL_low:8;
    void setSTL(uint16_t length);
    uint16_t getSTL();
    void setStartAddress(uint16_t address);
    uint16_t getStartAddress();
} PACKED;


struct eti_EOH {
    uint16_t MNSC;
    uint16_t CRC;
} PACKED;


struct eti_EOF {
    uint16_t CRC;
    uint16_t RFU;
} PACKED;


struct eti_TIST {
    uint32_t TIST;
} PACKED;

/* Windows port: the MNSC time structs hold 16 bits each. With uint32_t
 * bitfields GCC's packed attribute yields 2 bytes, but MSVC always reserves
 * the full 4-byte storage unit. uint16_t bitfields give 2 bytes with the
 * same bit layout on both compilers. */
struct eti_MNSC_TIME_0 {
    uint16_t type:4;
    uint16_t identifier:4;
    uint16_t rfa:8;
} PACKED;

struct eti_MNSC_TIME_1 {
    uint16_t second_unit:4;
    uint16_t second_tens:3;
    uint16_t accuracy:1;
    
    uint16_t minute_unit:4;
    uint16_t minute_tens:3;
    uint16_t sync_to_frame:1;
} PACKED;

struct eti_MNSC_TIME_2 {
    uint16_t hour_unit:4;
    uint16_t hour_tens:4;
    
    uint16_t day_unit:4;
    uint16_t day_tens:4;
} PACKED;

struct eti_MNSC_TIME_3 {
    uint16_t month_unit:4;
    uint16_t month_tens:4;
    
    uint16_t year_unit:4;
    uint16_t year_tens:4;
} PACKED;

struct eti_extension_TIME {
    uint32_t TIME_SECONDS;
} PACKED;

#pragma pack(pop)

/* Windows port: verify on-wire sizes on every compiler */
static_assert(sizeof(eti_SYNC)           == 4, "eti_SYNC must be 4 bytes");
static_assert(sizeof(eti_FC)             == 4, "eti_FC must be 4 bytes");
static_assert(sizeof(eti_STC)            == 4, "eti_STC must be 4 bytes");
static_assert(sizeof(eti_EOH)            == 4, "eti_EOH must be 4 bytes");
static_assert(sizeof(eti_EOF)            == 4, "eti_EOF must be 4 bytes");
static_assert(sizeof(eti_TIST)           == 4, "eti_TIST must be 4 bytes");
static_assert(sizeof(eti_MNSC_TIME_0)    == 2, "eti_MNSC_TIME_0 must be 2 bytes");
static_assert(sizeof(eti_MNSC_TIME_1)    == 2, "eti_MNSC_TIME_1 must be 2 bytes");
static_assert(sizeof(eti_MNSC_TIME_2)    == 2, "eti_MNSC_TIME_2 must be 2 bytes");
static_assert(sizeof(eti_MNSC_TIME_3)    == 2, "eti_MNSC_TIME_3 must be 2 bytes");
static_assert(sizeof(eti_extension_TIME) == 4, "eti_extension_TIME must be 4 bytes");


#endif // ETI_H
