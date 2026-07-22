# Pixel Adventure
Free open source game remake from [Pixel Frog's Pixel Adventure](https://pixelfrog-assets.itch.io/pixel-adventure-1)


## Platforms
- Only Windows


## Dependencies
- Sean Barrett's stb_image v2.27, stb_easy_font v1.1
- SDL3 rolling release from github main branch
- Dear ImGui rolling release from github main branch
- MaiHD's VectorMath
- GLAD
- Platforms C/C++ runtime and development toolchain
    - Windows: Windows SDK
    - Linux: Clang


## Building
- Run `scripts/download_deps.bat`/`scripts/download_deps.sh`
- Using cmake to build
- Worked platforms:
    - Windows
    - Linux (tested on Nobara+Wayland)


## Acknowledge
- Pixel Frog
- Deepnight and his LDtk, gameBase
- Modar Nasser's LDtkLoader (no more using)
- Sean Barrett's stb
- Dear ImGui
- SDL and community
- GLAD


## Meta
- Version 0.1.0-dev
- Language: Orthodox C++ (C++20)
- Framework: NoEngine Write by MaiHD
- License: UNLICENSE
- Copyright: MaiHD @ 2022 - 2026