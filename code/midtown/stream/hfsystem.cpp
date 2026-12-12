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

define_dummy_symbol(stream_hfsystem);

#include "hfsystem.h"

#include "core/platform_file.h"
#include "data7/pager.h"
#include "filestream.h"

#include <filesystem>
#include <string>
#include <system_error>

HierFileSystem HFS {};

aconst char* HierAllowPath = nullptr;
aconst char* HierPrefix = nullptr;
b32 LogOpenOn = false;

HierFileSystem::HierFileSystem() = default;
HierFileSystem::~HierFileSystem() = default;

b32 HierFileSystem::ChangeDir(const char* path)
{
    std::error_code error;
    std::filesystem::current_path(FQN(path), error);
    return !error;
}

static inline constexpr bool IsStdPath(const char* path) noexcept
{
    return (path[0] == '-') && !path[1];
}

Owner<Stream> HierFileSystem::CreateOn(const char* path, void* buffer, isize buffer_len)
{
    Ptr<FileStream> result = arnew FileStream(buffer, buffer_len, this);

    path = FQN(path);

    i32 error = IsStdPath(path) ? result->Stdout() : result->Create(path);

    if (error >= 0)
    {
        if (LogOpenOn)
            Displayf("::OPEN::%s", path);
    }
    else
    {
        result->Error("CreateOn.FileStream.Create");
        result.reset();
    }

    return as_owner result;
}

struct HierFileEntry
{
    std::filesystem::directory_iterator Current {};
    std::filesystem::directory_iterator End {};

    void inline FillInfo(FileInfo& info)
    {
        const std::string name = Current->path().filename().string();
        if (arts_strcpy(info.Path, name.c_str()) != 0)
            Errorf("Directory entry name is too long: '%s'", name.c_str());

        std::error_code error;
        info.IsDirectory = Current->is_directory(error);
        if (error)
            Errorf("Failed to inspect directory entry '%s': %s", name.c_str(), error.message().c_str());
    }
};

FileInfo* HierFileSystem::FirstEntry(const char* path)
{
    if (!QueryOn(path))
        return nullptr;

    std::error_code error;
    std::filesystem::directory_iterator current(FQN(path), error);
    if (error)
    {
        if (error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory)
            return nullptr;

        Errorf("Failed to enumerate directory '%s': %s", path, error.message().c_str());
        return nullptr;
    }

    if (current == std::filesystem::directory_iterator {})
        return nullptr;

    Ptr<FileInfo> result = arnew FileInfo();

    Ptr<HierFileEntry> context = arnew HierFileEntry();

    context->Current = current;
    context->FillInfo(*result);

    result->Context = context.release();

    return result.release();
}

b32 HierFileSystem::GetDir(char* buffer, isize buffer_len)
{
    if (buffer_len <= 0)
        return false;

    std::error_code error;
    const std::string path = std::filesystem::current_path(error).string();
    return !error && (arts_strcpy(buffer, static_cast<usize>(buffer_len), path.c_str()) == 0);
}

FileInfo* HierFileSystem::NextEntry(FileInfo* info)
{
    HierFileEntry* context = static_cast<HierFileEntry*>(info->Context);

    std::error_code error_code;
    context->Current.increment(error_code);
    if (error_code)
    {
        Errorf("Failed to enumerate directory: %s", error_code.message().c_str());
        delete context;
        delete info;
        return nullptr;
    }

    if (context->Current == context->End)
    {
        delete context;
        delete info;

        return nullptr;
    }

    context->FillInfo(*info);

    return info;
}

Owner<Stream> HierFileSystem::OpenOn(const char* path, b32 read_only, void* buffer, isize buffer_len)
{
    path = FQN(path);

    Ptr<FileStream> result = arnew FileStream(buffer, buffer_len, this);

    i32 error = 0;

    if (read_only && IsStdPath(path))
    {
        error = result->Stdin();
    }
    else
    {
        if (read_only && LogOpenOn)
            Displayf("::OPEN::%s", path);

        error = result->Open(path, read_only);
    }

    if (error < 0)
    {
        result->Error("OpenOn.FileStream.Open");
        result.reset();
    }

    return as_owner result;
}

b32 HierFileSystem::QueryOn(const char* path)
{
    if (const char* allowed = HierAllowPath)
    {
        if (!IsPhysicalPath(path))
        {
            usize folder_name_len = std::strcspn(path, "/\\:");

            while (*allowed)
            {
                usize allowed_len = std::strlen(allowed);

                if (!std::memcmp(path, allowed, std::min(allowed_len, folder_name_len)))
                    break;

                allowed += allowed_len + 1;
            }
        }

        if (*allowed == '\0')
            return false;

        Warningf("Allowing access to real file: '%s'", path);
    }

    std::error_code error;
    return std::filesystem::exists(FQN(path), error) && !error;
}

b32 HierFileSystem::ValidPath(const char*)
{
    return true;
}

const char* FQN(const char* path)
{
    const char* prefix = HierPrefix;

#ifdef _WIN32
    if (!prefix || !*prefix)
        return path;

    if (FileSystem::IsPhysicalPath(path))
        return path;

    static char buffer[ARTS_MAX_PATH]; // FIXME: Static buffer

    arts_strcpy(buffer, prefix);

    if (!FileSystem::IsPathSeparator(prefix[std::strlen(prefix) - 1]))
        arts_strcat(buffer, "\\");

    arts_strcat(buffer, path);

    return buffer;
#else
    static thread_local char buffer[ARTS_MAX_PATH];
    usize written = 0;

    const bool add_prefix = prefix && *prefix && !FileSystem::IsPhysicalPath(path);
    if (add_prefix)
    {
        const usize prefix_len = std::strlen(prefix);
        if (prefix_len >= sizeof(buffer))
            Quitf("File path prefix is too long.");

        std::memcpy(buffer, prefix, prefix_len);
        written = prefix_len;

        if (!written || !FileSystem::IsPathSeparator(buffer[written - 1]))
            buffer[written++] = '/';
    }

    const usize path_len = std::strlen(path);
    if (path_len >= sizeof(buffer) - written)
        Quitf("File path is too long: '%s'", path);

    std::memcpy(buffer + written, path, path_len + 1);
    for (usize i = 0; buffer[i]; ++i)
    {
        if (buffer[i] == '\\')
            buffer[i] = '/';
    }

    return buffer;
#endif
}

void PagerInfo_t::Read(void* buffer, u32 offset, u32 size)
{
    if (size == 0)
        size = Size - offset;

    offset += Offset;

    const auto bytes_read =
        platform::file::ReadAt(static_cast<platform::file::Handle>(Handle), buffer, size, offset);

    if (bytes_read != size)
    {
        char error[128];
        platform::file::FormatError(error, sizeof(error), platform::file::LastError());
        Errorf("PagerInfo_t(%s)::Read - Failed to read 0x%X bytes @ 0x%X: %s", GetPath(), size, offset, error);
    }
}