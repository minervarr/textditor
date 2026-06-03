# FreeType setup

CMakeLists.txt expects FreeType 2 sources at:

    app/src/main/cpp/freetype/

Clone it once:

    cd app/src/main/cpp
    git clone https://gitlab.freedesktop.org/freetype/freetype.git freetype --depth 1 --branch VER-2-13-2

The CMake build picks it up via `add_subdirectory(freetype)`.
No other setup needed — CMake builds it as a static lib automatically.
