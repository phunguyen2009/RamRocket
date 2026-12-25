cmake_minimum_required(VERSION 3.20)
project(RamRocket VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(RamRocket WIN32
    src/main.cpp
    src/config.cpp
    src/theme.cpp
    src/system_metrics.cpp
    src/memory_cleaner.cpp
    src/renderer.cpp
    src/widget_window.cpp
    resources/app.rc
)

target_compile_definitions(RamRocket PRIVATE
    UNICODE
    _UNICODE
    WINVER=0x0A00
    _WIN32_WINNT=0x0A00
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(RamRocket PRIVATE
    user32
    gdi32
    gdiplus
    shell32
    advapi32
    psapi
    pdh
)

if(MINGW)
    target_compile_options(RamRocket PRIVATE
        -Wall
        -Wextra
        -ffunction-sections
        -fdata-sections
        $<$<CONFIG:Release>:-O2>
    )
    target_link_options(RamRocket PRIVATE
        -municode
        -static
        -static-libgcc
        -static-libstdc++
        -Wl,--gc-sections
        $<$<CONFIG:Release>:-s>
    )
elseif(MSVC)
    target_compile_definitions(RamRocket PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(RamRocket PRIVATE
        /W4
        /utf-8
        $<$<CONFIG:Release>:/O2>
    )
    target_link_options(RamRocket PRIVATE
        /ENTRY:wWinMainCRTStartup
        /MANIFEST:NO
    )
endif()
