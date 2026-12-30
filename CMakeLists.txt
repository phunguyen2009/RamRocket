cmake_minimum_required(VERSION 3.20)
project(RamRocket VERSION 1.5.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RAMROCKET_WIN_LIBS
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

function(ramrocket_configure_compile target_name)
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
    elseif(MSVC)
        set_property(TARGET ${target_name} PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        target_compile_definitions(${target_name} PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_options(${target_name} PRIVATE
            /W4
            /utf-8
            $<$<CONFIG:Release>:/O2>
        )
    endif()
endfunction()

function(ramrocket_configure_link target_name is_gui)
    if(MINGW)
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
        if(${is_gui})
            target_link_options(${target_name} PRIVATE
                /ENTRY:wWinMainCRTStartup
                /MANIFEST:NO
            )
        endif()
    endif()
endfunction()

# Generate version-synced manifest (includes PerMonitorV2 + longPathAware)
set(RAMROCKET_GEN_MANIFEST "${CMAKE_CURRENT_BINARY_DIR}/generated/app.manifest")
configure_file(resources/app.manifest.in "${RAMROCKET_GEN_MANIFEST}" @ONLY)

# Compile shared core modules once across RamRocket and RamRocketTests
add_library(ramrocket_core OBJECT
    src/config.cpp
    src/theme.cpp
    src/system_metrics.cpp
    src/memory_cleaner.cpp
    src/platform_tasks.cpp
    src/renderer.cpp
)
target_include_directories(ramrocket_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
ramrocket_configure_compile(ramrocket_core)

set_source_files_properties(resources/app.rc PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/ramrocket.ico;${RAMROCKET_GEN_MANIFEST}"
    COMPILE_DEFINITIONS "RR_GENERATED_MANIFEST=\"${RAMROCKET_GEN_MANIFEST}\""
)

add_executable(RamRocket WIN32
    src/main.cpp
    src/widget_window.cpp
    $<TARGET_OBJECTS:ramrocket_core>
    resources/app.rc
)
target_include_directories(RamRocket PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(RamRocket PRIVATE ${RAMROCKET_WIN_LIBS})
ramrocket_configure_compile(RamRocket)
ramrocket_configure_link(RamRocket TRUE)

# Prevent MinGW GCC from linking default-manifest.o alongside our custom RT_MANIFEST in app.rc
if(MINGW)
    set(RAMROCKET_NO_DEFAULT_MANIFEST_SPECS "${CMAKE_CURRENT_BINARY_DIR}/generated/no_default_manifest.specs")
    file(WRITE "${RAMROCKET_NO_DEFAULT_MANIFEST_SPECS}"
        "*endfile:\n"
        "%{mdaz-ftz:crtfastmath.o%s;Ofast|ffast-math|funsafe-math-optimizations:%{!shared:%{!mno-daz-ftz:crtfastmath.o%s}}} %{fvtable-verify=none:%s; fvtable-verify=preinit:vtv_end.o%s; fvtable-verify=std:vtv_end.o%s} crtend.o%s\n"
    )
    target_link_options(RamRocket PRIVATE "-specs=${RAMROCKET_NO_DEFAULT_MANIFEST_SPECS}")
endif()

enable_testing()
add_executable(RamRocketTests
    tests/unit_tests.cpp
    $<TARGET_OBJECTS:ramrocket_core>
)
target_include_directories(RamRocketTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(RamRocketTests PRIVATE ${RAMROCKET_WIN_LIBS})
ramrocket_configure_compile(RamRocketTests)
ramrocket_configure_link(RamRocketTests FALSE)
add_test(NAME RamRocketTests COMMAND RamRocketTests)
add_test(NAME RamRocketThemeValidation
         COMMAND RamRocketTests --validate-themes "${CMAKE_CURRENT_SOURCE_DIR}/themes")
