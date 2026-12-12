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

#pragma once

#include <cstddef>
#include <cstdint>

namespace platform::file
{
    using Handle = std::intptr_t;
    inline constexpr Handle InvalidHandle = -1;

    Handle Open(const char* path, bool read_only, bool create);
    Handle DuplicateStandard(int descriptor);
    bool Close(Handle handle);
    std::ptrdiff_t Read(Handle handle, void* buffer, std::size_t size);
    std::ptrdiff_t Write(Handle handle, const void* buffer, std::size_t size);
    std::int64_t Seek(Handle handle, std::int64_t offset, int origin);
    std::int64_t Size(Handle handle);
    void* MapReadOnly(Handle handle, std::size_t size);
    bool Unmap(void* address, std::size_t size);
    std::ptrdiff_t ReadAt(Handle handle, void* buffer, std::size_t size, std::int64_t offset);
    int LastError();
    void FormatError(char* buffer, std::size_t size, int error);
}
