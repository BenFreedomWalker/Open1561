newoption {
   trigger     = "MM1_GAME_DIRECTORY",
   description = "Path to MM1 Game Directory",
}

newoption {
   trigger     = "MM1_COMMAND_LINE",
   description = "Command Line for MM1",
}

newoption {
   trigger     = "clang",
   description = "Use the clang-cl compiler",
}

ROOT_DIR = os.getcwd()

local function read_file_line(file)
    if not os.isfile(file) then
        return nil
    end

    return io.lines(file)()
end

MM1_GAME_DIRECTORY = _OPTIONS["MM1_GAME_DIRECTORY"] or read_file_line("GameDirectory.txt")
MM1_COMMAND_LINE = _OPTIONS["MM1_COMMAND_LINE"] or read_file_line("CommandLine.txt")

workspace "Open1560"
    location "build"

    filter { "options:clang", "platforms:Win32" }
        toolset "msc-ClangCL"

    filter {}

    configurations { "Debug", "Release", "Final" }
    platforms { "Win32", "Linux32" }

    local build_number = os.getenv("GITHUB_RUN_NUMBER")

    if build_number ~= nil then
        local build_string = build_number

        local build_commit = os.getenv("GITHUB_SHA")

        if build_commit ~= nil then
            build_string = build_string .. " / " .. build_commit
        end

        defines { "CI_BUILD_STRING=\\\"" .. build_string .. "\\\"" }
    end

    multiprocessorcompile "On"
    editAndContinue "Off"
    symbols "On"
    inlining "Auto"
    intrinsics "On"
    incrementallink "Off"

    filter "kind:*App or SharedLib"
        targetdir "bin/%{prj.name}/%{cfg.platform}_%{cfg.buildcfg}"

    filter "configurations:Debug"
        optimize "Debug"
        defines { "_DEBUG", "ARTS_DEBUG" }

    filter "configurations:Release"
        optimize "On"

    filter "configurations:Final"
        optimize "Full"
        defines { "NDEBUG", "ARTS_FINAL" }
        functionlevellinking "On"

    filter "platforms:Win32"
        system "windows"
        architecture "x86"
        vectorextensions "SSE2"
        staticruntime "On"

    filter "platforms:Linux32"
        system "linux"
        architecture "x86"
        toolset "gcc"
        vectorextensions "SSE2"
        staticruntime "Off"
        buildoptions { "-m32", "-msse2" }
        linkoptions { "-m32" }

    filter "toolset:msc*"
        buildoptions { "/permissive-", "/utf-8", "/Oy-" }

    filter "toolset:msc-v*"
        buildoptions { "/Zc:throwingNew" }

    filter {}
    
group "Third Party"
    include "vendor"

group ""
    include "code"
