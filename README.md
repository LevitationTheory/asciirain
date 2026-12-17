# ASCII Rain (FFGL effect for Resolume)

The incoming picture is rendered out of falling text. Every column carries drops: a drop's bright head writes glyphs that
are picked from, and coloured by, the picture underneath, and the trail behind it fades. Make the trail long and the text
paints the whole image as it falls.

## Build for macOS (Intel by default)

    git clone https://github.com/resolume/ffgl.git
    ./mac/build_mac.sh /path/to/ffgl            # x86_64
    ./mac/build_mac.sh /path/to/ffgl arm64      # Apple Silicon, or "x86_64;arm64" for universal

Needs Xcode command line tools and CMake. The script builds `AsciiRain.bundle` and copies it to
`~/Documents/Resolume Arena/Extra Effects/`. Restart Resolume.

## Build for Windows 11 (x64)

Needs Visual Studio 2022 (Desktop development with C++) and the same SDK checkout. From
"x64 Native Tools Command Prompt for VS 2022":

    windows\build_windows.bat C:\path\to\ffgl

It copies the sources into the SDK tree, builds `windows\AsciiRain.vcxproj` (v143, Release x64, the SDK's bundled GLEW) and
prints the path of `AsciiRain.dll`. Copy it to `%USERPROFILE%\Documents\Resolume Arena\Extra Effects\` and restart Resolume.

## Controls

| Param | What it does |
|---|---|
| Char Size | Character height, 6 to 48 px. |
| Fall Speed | Rows per second. Changing it never makes the rain jump. |
| Trail | Short streaks to long fades that paint the whole picture. |
| Density | Share of columns that carry a drop (two drops per column are layered). |
| Glyphs | **Ramp**: glyph density follows picture brightness (` . : - = + * # % @`). **Binary**: 0 and 1. **Katakana**: random katakana-style glyphs. **Mixed**: random glyphs at the head, brightness ramp behind it. |
| Flicker | How fast glyphs change (Binary, Katakana, Mixed). |
| Brightness | Output gain. |
| Threshold | Dark parts of the picture below this stay empty. |
| Color | **Image** (glyphs take the picture's colour), **Matrix** green, **Mono** white, **Rainbow**. |
| Head Glow | White-hot leading glyph of each drop. |
| Background | Dim clean picture under the text (0 = text only). |
| Direction | Down or Up. |

## Status

The fragment shader was validated with glslangValidator and rendered in a headless OpenGL 4.5 context to check the look.
The plugin compiles and links against the Resolume FFGL SDK on Linux and compiles against the Windows headers
(mingw-w64 cross check). The Xcode and Visual Studio builds and a run inside Resolume have not been tested here, so the
first build and load on your machines is the real test.
