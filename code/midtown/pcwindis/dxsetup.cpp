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

define_dummy_symbol(pcwindis_dxsetup);

#include "dxsetup.h"

#include "agisdl/sdlsetup.h"
#include "data7/speed.h"
#include "data7/timer.h"
#include "dxinit.h"
#include "localize/localize.h"
#include "midtown.h"
#include "mmui/graphics.h"
#include "setupdata.h"

#if defined(_WIN32)
#    include "core/minwin.h"
#else
#    include <SDL3/SDL_messagebox.h>
#    include <cstdlib>
#endif

static bool dxiShowMessage(const char* message, const char* title, bool confirm)
{
#if defined(_WIN32)
    return MessageBoxA(NULL, message, title, confirm ? MB_OKCANCEL : MB_OK) == IDOK;
#else
    if (!confirm)
        return SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message, nullptr) == 0;

    const SDL_MessageBoxButtonData buttons[] {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "OK"},
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel"},
    };
    const SDL_MessageBoxData data {
        SDL_MESSAGEBOX_INFORMATION, nullptr, title, message,
        static_cast<int>(std::size(buttons)), buttons, nullptr
    };
    int button = 0;
    return SDL_ShowMessageBox(&data, &button) == 0 && button == 1;
#endif
}

static mem::cmd_param PARAM_config {"config"};
static mem::cmd_param PARAM_sw {"sw"};

i32 dxiCpuSpeed = 0;

void dxiConfig([[maybe_unused]] i32 argc, [[maybe_unused]] char** argv)
{
    dxiCpuSpeed = ComputeCpuSpeed();

    bool (*validate)() = nullptr;
    void (*enumerate)() = nullptr;
    bool show_message = false;

    {
        validate = ValidateRenderersSDL;
        enumerate = EnumerateRenderersSDL;
        show_message = false;
    }

    if (PARAM_config.get_or(false) || !dxiReadConfigFile() || !validate())
    {
        if (show_message)
        {
            if (!dxiShowMessage(LOC_STR(MM_IDS_DETECTING_GPU), APPTITLE, true))
            {
                Errorf("User declined GPU detection");
#if defined(_WIN32)
    #if defined(_WIN32)
            ExitProcess(0);
#else
            std::exit(0);
#endif
#else
                std::exit(0);
#endif
            }
        }

        std::memset(dxiInfo, 0, sizeof(dxiInfo));
        dxiRendererChoice = -1;
        dxiRendererCount = 0;

        Timer detect_time;
        enumerate();
        Displayf("DETECT TIME: %f ms", detect_time.TimeMS());

        if (dxiRendererCount == 0)
        {
            dxiShowMessage(LOC_STR(MM_IDS_NO_RENDERERS), APPTITLE, false);
            ExitProcess(0);
        }

        if (dxiRendererChoice == -1)
            dxiRendererChoice = std::min<i32>(1, dxiRendererCount - 1);

        dxiWriteConfigFile();
        AutoDetect(-1, -1);
    }

    if (PARAM_sw)
    {
        for (i32 i = 0; i < dxiRendererCount; ++i)
        {
            if (IsSoftwareRenderer(dxiInfo[i].Type))
            {
                dxiRendererChoice = i;
                break;
            }
        }
    }
}