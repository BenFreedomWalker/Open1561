/*
    Open1560 - An Open Source Re-Implementation of Midtown Madness 1 Beta
    Copyright (C) 2020 Brick

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "virtual_memory.h"

#ifdef _WIN32
#    include "minwin.h"
#else
#    include <sys/mman.h>
#    include <unistd.h>
#endif

namespace platform
{
    std::size_t AllocationGranularity()
    {
#ifdef _WIN32
        SYSTEM_INFO system_info {};
        GetSystemInfo(&system_info);
        return system_info.dwAllocationGranularity;
#else
        const long page_size = sysconf(_SC_PAGESIZE);
        return (page_size > 0) ? static_cast<std::size_t>(page_size) : 4096;
#endif
    }

    void* AllocatePages(std::size_t size, bool committed)
    {
#ifdef _WIN32
        return VirtualAlloc(nullptr, size, committed ? (MEM_RESERVE | MEM_COMMIT) : MEM_RESERVE,
            committed ? PAGE_READWRITE : PAGE_NOACCESS);
#else
        const int protection = committed ? (PROT_READ | PROT_WRITE) : PROT_NONE;
        void* address = mmap(nullptr, size, protection, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        return (address == MAP_FAILED) ? nullptr : address;
#endif
    }

    bool CommitPages(void* address, std::size_t size)
    {
#ifdef _WIN32
        return VirtualAlloc(address, size, MEM_COMMIT, PAGE_READWRITE) != nullptr;
#else
        return mprotect(address, size, PROT_READ | PROT_WRITE) == 0;
#endif
    }

    bool DecommitPages(void* address, std::size_t size)
    {
#ifdef _WIN32
        return VirtualFree(address, size, MEM_DECOMMIT) != 0;
#else
        return (madvise(address, size, MADV_DONTNEED) == 0) && (mprotect(address, size, PROT_NONE) == 0);
#endif
    }

    bool FreePages(void* address, std::size_t size)
    {
#ifdef _WIN32
        (void) size;
        return VirtualFree(address, 0, MEM_RELEASE) != 0;
#else
        return munmap(address, size) == 0;
#endif
    }
}
