-- Blackjack (2PA, practice 2). Generate with generate_vs.bat (or generate_xcode.sh).
-- API documentation: run doxygen in this folder (see Doxyfile).

workspace "Blackjack"
  configurations { "Debug", "Release" }
  location "build"
  startproject "blackjack_esat"
  warnings "Extra"
  cppdialect "C++20"
  includedirs { "include" }

  filter "system:windows"
    architecture "x86_64"

  filter "configurations:Debug"
    defines { "DEBUG" }
    symbols "On"

  filter "configurations:Release"
    defines { "NDEBUG" }
    optimize "On"

  filter {}

-- Your player, as a library others can link.
function link_bots()
  includedirs { "deps/bots/include" }

  filter "system:windows"
    libdirs { "deps/bots/lib/$(PlatformToolset)/%{cfg.buildcfg}" }
    links { "dumb_bot", "smart_bot" }

  filter {}
end

project "player"
  kind "StaticLib"
  targetname "calita_bot"
  files { "player/**", "deps/bots/include/bots/calita_bot.hpp" }
  includedirs { "deps/bots/include" }

-- Run a short game without opening the graphical window.
project "blackjack_console"
  kind "ConsoleApp"
  files { "src/console/**", "src/game/blackjack_model.cpp", "src/game/game_rules.cpp",
          "src/game/human_player.cpp" }
  includedirs { "deps/bots/include" }
  links { "player" }

project "blackjack_esat"
  kind "ConsoleApp"
  debugdir (_MAIN_SCRIPT_DIR)
  files { "include/**", "src/game/**", "src/esat/**" }
  includedirs { "deps/esat/include" }
  links { "player" }
  link_bots()

  filter "system:windows"
    libdirs { "deps/esat/lib/win_x64" }
    links { "opengl32", "user32", "gdi32", "shell32" }
    linkoptions { "/IGNORE:4099" }  -- ESAT ships without .pdb

  filter { "system:windows", "configurations:Debug" }
    links { "ESAT_d" }

  filter { "system:windows", "configurations:Release" }
    links { "ESAT" }

  filter "system:macosx"
    libdirs { "deps/esat/lib/macos64" }
    links { "ESAT", "OpenGL.framework", "Cocoa.framework",
            "CoreVideo.framework", "IOKit.framework",
            "AudioToolbox.framework" }

