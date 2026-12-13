arts_component "pcwindis"
    filter "platforms:Win32"
        files {
            "dxinit.cpp",
            "dxinit.h",
            "dxsetup.cpp",
            "dxsetup.h",
            "pcwindis.cpp",
            "pcwindis.h",
            "sdldinput.cpp",
            "sdldinput.h",
            "setupdata.cpp",
            "setupdata.h",
        }

        includeSDL3()
    filter {}

    filter "platforms:Linux32"
        files {
            "dxinit.cpp",
            "dxinit.h",
            "dxsetup.cpp",
            "dxsetup.h",
            "pcwindis.cpp",
            "pcwindis.h",
            "sdldinput.cpp",
            "sdldinput.h",
            "setupdata.cpp",
            "setupdata.h",
        }

        includeSDL3()
    filter {}
