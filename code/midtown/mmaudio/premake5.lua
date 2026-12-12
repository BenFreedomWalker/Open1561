arts_component "mmaudio"
    files {
        "audstream.cpp",
        "audstream.h",
        "crevbuf.cpp",
        "crevbuf.h",
        "creverb.cpp",
        "creverb.h",
        "dupbufcreator.cpp",
        "dupbufcreator.h",
        "eaxguid.cpp",
        "eaxguid.h",
        "head.cpp",
        "head.h",
        "manager.cpp",
        "manager.h",
        "mmvoicecommentary.cpp",
        "mmvoicecommentary.h",
        "sound.cpp",
        "sound.h",
        "soundobj.cpp",
        "soundobj.h",
        "streamobj.cpp",
        "streamobj.h",
    }

filter "platforms:Win32"
    files {
        "cd.cpp",
        "cd.h",
        "dsglobal.cpp",
        "dsglobal.h",
        "mixer.cpp",
        "mixer.h",
    }
filter {}
