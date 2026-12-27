cmake_minimum_required(VERSION 3.20)
project(RamRocket VERSION 1.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(ramrocket_configure_target target_name is_gui)
    target_compile_definitions(${target_name} PRIVATE
        UNICODE
        _UNICODE
        WINVER=0x0A00
        _WIN32_WINNT=0x0A00
        WIN32_LEAN_AND_MEAN
        RAMROCKET_VER_MAJOR=${PROJECT_VERSION_MAJOR}
        RAMROCKET_VER_MINOR=${PROJECT_VERSION_MINOR}
        RAMROCKET_VER_PATCH=${PROJECT_VERSION_PATCH}
    )
    if(MINGW)
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -ffunction-sections
            -fdata-sections
            $<$<CONFIG:Release>:-O2>
        )
        target_link_options(${target_name} PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
            -Wl,--gc-sections
            $<$<CONFIG:Release>:-s>
        )
        if(${is_gui})
            target_link_options(${target_name} PRIVATE -municode)
        endif()
    elseif(MSVC)
        set_property(TARGET ${target_name} PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        target_compile_definitions(${target_name} PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_options(${target_name} PRIVATE
            /W4
            /utf-8
            $<$<CONFIG:Release>:/O2>
        )
        if(${is_gui})
            target_link_options(${target_name} PRIVATE
                /ENTRY:wWinMainCRTStartup
                /MANIFEST:NO
            )
        endif()
    endif()
endfunction()

set_source_files_properties(resources/app.rc PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/ramrocket.ico;${CMAKE_CURRENT_SOURCE_DIR}/resources/app.manifest"
)

add_executable(RamRocket WIN32
    src/main.cpp
    src/config.cpp
    src/theme.cpp
    src/system_metrics.cpp
    src/memory_cleaner.cpp
    src/platform_tasks.cpp
    src/renderer.cpp
    src/widget_window.cpp
    resources/app.rc
)
target_link_libraries(RamRocket PRIVATE
    user32
    gdi32
    gdiplus
    shell32
    advapi32
    psapi
    pdh
    iphlpapi
    ole32
    oleaut32
    taskschd
    winhttp
)
ramrocket_configure_target(RamRocket TRUE)

enable_testing()
add_executable(RamRocketTests
    tests/unit_tests.cpp
    src/config.cpp
    src/theme.cpp
    src/system_metrics.cpp
    src/memory_cleaner.cpp
    src/platform_tasks.cpp
    src/renderer.cpp
)
target_include_directories(RamRocketTests PRIVATE src)
target_link_libraries(RamRocketTests PRIVATE
    user32
    gdi32
    gdiplus
    shell32
    advapi32
    psapi
    pdh
    iphlpapi
    ole32
    oleaut32
    taskschd
    winhttp
)
ramrocket_configure_target(RamRocketTests FALSE)
add_test(NAME RamRocketTests COMMAND RamRocketTests)
