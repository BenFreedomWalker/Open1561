/*
    Open1560 - An Open Source Re-Implementation of Midtown Madness 1 Beta
    Copyright (C) 2020 Brick

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#pragma once

#if defined(_WIN32)
#    include <guiddef.h>
#else
#    include <stdint.h>

// Windows-compatible 16-byte GUID layout for non-Windows targets.
struct GUID
{
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
};

// The vendored EAX headers use DEFINE_GUID but do not include a
// platform-independent definition of it.
#    ifndef DEFINE_GUID
#        define DEFINE_GUID(name, d1, d2, d3, b1, b2, b3, b4, b5, b6, b7, b8) \
            static const GUID name = {d1, d2, d3, {b1, b2, b3, b4, b5, b6, b7, b8}}
#    endif
#endif

static_assert(sizeof(GUID) == 16, "GUID must retain the Windows 16-byte layout");
