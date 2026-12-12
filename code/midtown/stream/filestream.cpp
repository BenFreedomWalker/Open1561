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

define_dummy_symbol(stream_filestream);

#include "filestream.h"

FileStream::FileStream(void* buffer, isize buffer_size, FileSystem* file_system)
    : Stream(buffer, buffer_size, file_system)
{}

FileStream::~FileStream()
{
    Close();
}

i32 FileStream::Close()
{
    Flush();

    i32 result = -1;

    if (file_mapping_ != nullptr)
    {
        if (!platform::file::Unmap(file_mapping_, file_mapping_size_))
            Errorf("Failed to unmap file data.");
        file_mapping_ = nullptr;
        file_mapping_size_ = 0;
    }

    if (pager_handle_ != platform::file::InvalidHandle)
    {
        platform::file::Close(pager_handle_);
        pager_handle_ = platform::file::InvalidHandle;
    }

    if (file_handle_ != platform::file::InvalidHandle)
    {
        result = platform::file::Close(file_handle_) ? 1 : -1;
        file_handle_ = platform::file::InvalidHandle;
    }

    return result;
}

i32 FileStream::Create(const char* path)
{
    if (file_handle_ != platform::file::InvalidHandle)
        return -1;

    file_handle_ = platform::file::Open(path, false, true);

    return (file_handle_ != platform::file::InvalidHandle) ? 1 : -1;
}

void* FileStream::GetMapping()
{
    return file_mapping_;
}

usize FileStream::GetPagerHandle()
{
    return static_cast<usize>(pager_handle_);
}

i32 FileStream::Open(const char* path, b32 read_only)
{
    if (file_handle_ != platform::file::InvalidHandle)
        return -1;

    file_handle_ = platform::file::Open(path, read_only, false);

    if (file_handle_ == platform::file::InvalidHandle)
        return -1;

    if (read_only)
    {
        pager_handle_ = platform::file::Open(path, true, false);

        if (pager_handle_ == platform::file::InvalidHandle)
            return -1;

        if (EnableBinaryFileMapping)
        {
            // TODO: Only map .ar files?
            // TODO: Only map when requested?
            const std::int64_t size = platform::file::Size(pager_handle_);
            if (size <= 0)
                return -1;

            file_mapping_ = platform::file::MapReadOnly(pager_handle_, static_cast<usize>(size));
            if (file_mapping_ == nullptr)
                return -1;

            file_mapping_size_ = static_cast<usize>(size);
            flags_ |= ARTS_STREAM_SUPPORTS_MAPPING;
        }
    }

    return 1;
}

isize FileStream::RawRead(void* ptr, isize size)
{
    if (size <= 0)
        return 0;

    const std::ptrdiff_t result = platform::file::Read(file_handle_, ptr, static_cast<usize>(size));
    return (result > 0) ? static_cast<isize>(result) : 0;
}

i32 FileStream::RawSeek(i32 pos)
{
    return static_cast<i32>(platform::file::Seek(file_handle_, pos, SEEK_SET));
}

i32 FileStream::RawSize()
{
    return static_cast<i32>(platform::file::Size(file_handle_));
}

i32 FileStream::RawTell()
{
    return static_cast<i32>(platform::file::Seek(file_handle_, 0, SEEK_CUR));
}

isize FileStream::RawWrite(const void* ptr, isize size)
{
    if (size <= 0)
        return 0;

    const std::ptrdiff_t result = platform::file::Write(file_handle_, ptr, static_cast<usize>(size));
    return (result > 0) ? static_cast<isize>(result) : 0;
}

i32 FileStream::Stderr()
{
    if (file_handle_ != platform::file::InvalidHandle)
        return -1;

    file_handle_ = platform::file::DuplicateStandard(2);

    return (file_handle_ != platform::file::InvalidHandle) ? 1 : -1;
}

i32 FileStream::Stdin()
{
    if (file_handle_ != platform::file::InvalidHandle)
        return -1;

    file_handle_ = platform::file::DuplicateStandard(0);

    return (file_handle_ != platform::file::InvalidHandle) ? 1 : -1;
}

i32 FileStream::Stdout()
{
    if (file_handle_ != platform::file::InvalidHandle)
        return -1;

    file_handle_ = platform::file::DuplicateStandard(1);

    return (file_handle_ != platform::file::InvalidHandle) ? 1 : -1;
}

i32 FileStream::GetError(char* buf, isize buf_len)
{
    const int error = platform::file::LastError();
    platform::file::FormatError(buf, static_cast<usize>(buf_len), error);
    return error;
}

static mem::cmd_param PARAM_mapping {"mapping"};

hook_func(INIT_main, [] { EnableBinaryFileMapping = PARAM_mapping.get_or(false); });