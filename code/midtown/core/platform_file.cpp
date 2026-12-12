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

#include "platform_file.h"

#ifdef _WIN32
#    include "minwin.h"
#    include <io.h>
#else
#    include <cerrno>
#    include <cstdio>
#    include <cstring>
#    include <fcntl.h>
#    include <sys/mman.h>
#    include <sys/stat.h>
#    include <sys/types.h>
#    include <unistd.h>
#endif

namespace platform::file
{
    Handle Open(const char* path, bool read_only, bool create)
    {
#ifdef _WIN32
        HANDLE handle = CreateFileA(path, read_only ? GENERIC_READ : (GENERIC_READ | GENERIC_WRITE),
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, create ? CREATE_ALWAYS : OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        return (handle == INVALID_HANDLE_VALUE) ? InvalidHandle : reinterpret_cast<Handle>(handle);
#else
        const int access = read_only ? O_RDONLY : O_RDWR;
        const int flags = access | (create ? (O_CREAT | O_TRUNC) : 0);
        return ::open(path, flags, 0666);
#endif
    }

    Handle DuplicateStandard(int descriptor)
    {
#ifdef _WIN32
        const DWORD standard_handle =
            descriptor == 0 ? STD_INPUT_HANDLE : (descriptor == 1 ? STD_OUTPUT_HANDLE : STD_ERROR_HANDLE);
        HANDLE duplicate = nullptr;
        if (!DuplicateHandle(GetCurrentProcess(), GetStdHandle(standard_handle), GetCurrentProcess(), &duplicate, 0,
                FALSE, DUPLICATE_SAME_ACCESS))
            return InvalidHandle;
        return reinterpret_cast<Handle>(duplicate);
#else
        return ::dup(descriptor);
#endif
    }

    bool Close(Handle handle)
    {
#ifdef _WIN32
        return CloseHandle(reinterpret_cast<HANDLE>(handle)) != 0;
#else
        return ::close(static_cast<int>(handle)) == 0;
#endif
    }

    std::ptrdiff_t Read(Handle handle, void* buffer, std::size_t size)
    {
#ifdef _WIN32
        DWORD bytes_read = 0;
        if (!ReadFile(reinterpret_cast<HANDLE>(handle), buffer, static_cast<DWORD>(size), &bytes_read, nullptr))
            return -1;
        return bytes_read;
#else
        return ::read(static_cast<int>(handle), buffer, size);
#endif
    }

    std::ptrdiff_t Write(Handle handle, const void* buffer, std::size_t size)
    {
#ifdef _WIN32
        DWORD bytes_written = 0;
        if (!WriteFile(reinterpret_cast<HANDLE>(handle), buffer, static_cast<DWORD>(size), &bytes_written, nullptr))
            return -1;
        return bytes_written;
#else
        return ::write(static_cast<int>(handle), buffer, size);
#endif
    }

    std::int64_t Seek(Handle handle, std::int64_t offset, int origin)
    {
#ifdef _WIN32
        LARGE_INTEGER distance {};
        LARGE_INTEGER position {};
        distance.QuadPart = offset;
        const DWORD method = origin == SEEK_SET ? FILE_BEGIN : (origin == SEEK_CUR ? FILE_CURRENT : FILE_END);
        if (!SetFilePointerEx(reinterpret_cast<HANDLE>(handle), distance, &position, method))
            return -1;
        return position.QuadPart;
#else
        return ::lseek(static_cast<int>(handle), offset, origin);
#endif
    }

    std::int64_t Size(Handle handle)
    {
#ifdef _WIN32
        LARGE_INTEGER size {};
        if (!GetFileSizeEx(reinterpret_cast<HANDLE>(handle), &size))
            return -1;
        return size.QuadPart;
#else
        struct stat info {};
        if (::fstat(static_cast<int>(handle), &info) != 0)
            return -1;
        return info.st_size;
#endif
    }

    void* MapReadOnly(Handle handle, std::size_t size)
    {
#ifdef _WIN32
        HANDLE mapping =
            CreateFileMappingA(reinterpret_cast<HANDLE>(handle), nullptr, PAGE_READONLY, 0, 0, nullptr);
        if (!mapping)
            return nullptr;

        void* address = MapViewOfFile(mapping, FILE_MAP_READ | FILE_MAP_COPY, 0, 0, size);
        CloseHandle(mapping);
        return address;
#else
        void* address = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, static_cast<int>(handle), 0);
        return (address == MAP_FAILED) ? nullptr : address;
#endif
    }

    bool Unmap(void* address, std::size_t size)
    {
#ifdef _WIN32
        (void) size;
        return UnmapViewOfFile(address) != 0;
#else
        return munmap(address, size) == 0;
#endif
    }

    std::ptrdiff_t ReadAt(Handle handle, void* buffer, std::size_t size, std::int64_t offset)
    {
#ifdef _WIN32
        OVERLAPPED overlapped {};
        overlapped.Offset = static_cast<DWORD>(offset);
        overlapped.OffsetHigh = static_cast<DWORD>(static_cast<std::uint64_t>(offset) >> 32);
        DWORD bytes_read = 0;
        if (!ReadFile(reinterpret_cast<HANDLE>(handle), buffer, static_cast<DWORD>(size), &bytes_read, &overlapped))
            return -1;
        return bytes_read;
#else
        return ::pread(static_cast<int>(handle), buffer, size, offset);
#endif
    }

    int LastError()
    {
#ifdef _WIN32
        return static_cast<int>(GetLastError());
#else
        return errno;
#endif
    }

    void FormatError(char* buffer, std::size_t size, int error)
    {
#ifdef _WIN32
        FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, nullptr, static_cast<DWORD>(error), LANG_SYSTEM_DEFAULT, buffer,
            static_cast<DWORD>(size), nullptr);
#else
        std::snprintf(buffer, size, "%s", std::strerror(error));
#endif
    }
}
