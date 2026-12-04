/*
   Portable aligned memory allocation.

   posix_memalign() does not exist on Windows, and memory from
   _aligned_malloc() must be released with _aligned_free(), not free().
   Use aligned_alloc_compat()/aligned_free_compat() as a matched pair.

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

#pragma once

#include <cstddef>
#include <cstdlib>
#include <cerrno>

#if defined(_WIN32)
#  include <malloc.h>
#endif

/* Returns 0 on success or an errno value, like posix_memalign(). */
inline int aligned_alloc_compat(void **memptr, size_t alignment, size_t size)
{
#if defined(_WIN32)
    *memptr = _aligned_malloc(size, alignment);
    return *memptr ? 0 : ENOMEM;
#else
    return posix_memalign(memptr, alignment, size);
#endif
}

inline void aligned_free_compat(void *ptr)
{
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    free(ptr);
#endif
}
