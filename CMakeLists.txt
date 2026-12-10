cmake_minimum_required(VERSION 3.25)
project(Quantra VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static MSVC runtime so packaged exes run on clean Windows installs
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Dependencies
include(FetchContent)

# nlohmann_json
message(STATUS "Fetching nlohmann_json...")
FetchContent_Declare(
    nlohmann_json
    URL "https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# Platform detection and specific dependencies
set(PLATFORM_SOURCES)
set(PLATFORM_LIBS)

if(WIN32)
    message(STATUS "Configuring for Windows (Win32 + Microsoft Edge WebView2)")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/FindOrFetchWebView2.cmake)

    list(APPEND PLATFORM_SOURCES
        src/platform/windows/win32_window.hpp
        src/platform/windows/win32_window.cpp
        src/platform/windows/webview2_impl.hpp
        src/platform/windows/webview2_impl.cpp
        src/platform/windows/platform_services_win32.cpp
    )

    list(APPEND PLATFORM_LIBS
        Microsoft::WebView2
        user32
        gdi32
        ole32
        oleaut32
        shell32
        shlwapi
        winhttp
        dbghelp
    )
elseif(APPLE)
    message(STATUS "Configuring for macOS (Cocoa + WKWebView)")
    enable_language(OBJCXX)
    list(APPEND PLATFORM_SOURCES src/platform_services_stub.cpp)

    list(APPEND PLATFORM_SOURCES
        src/platform/macos/app_loop.h
        src/platform/macos/app_loop.mm
        src/platform/macos/cocoa_window.h
        src/platform/macos/cocoa_window.mm
        src/platform/macos/wkwebview_impl.h
        src/platform/macos/wkwebview_impl.mm
    )

    find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
    find_library(WEBKIT_FRAMEWORK WebKit REQUIRED)
    list(APPEND PLATFORM_LIBS ${COCOA_FRAMEWORK} ${WEBKIT_FRAMEWORK})
elseif(UNIX)
    message(STATUS "Configuring for Linux (GTK + WebKitGTK)")
    list(APPEND PLATFORM_SOURCES src/platform_services_stub.cpp)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
    pkg_check_modules(WEBKIT REQUIRED webkit2gtk-4.1)
    if(NOT WEBKIT_FOUND)
        pkg_check_modules(WEBKIT REQUIRED webkit2gtk-4.0)
    endif()

    list(APPEND PLATFORM_SOURCES
        src/platform/linux/gtk_window.hpp
        src/platform/linux/gtk_window.cpp
        src/platform/linux/webkit_impl.hpp
        src/platform/linux/webkit_impl.cpp
    )

    list(APPEND PLATFORM_LIBS ${GTK3_LIBRARIES} ${WEBKIT_LIBRARIES})
endif()

# Core static library
add_library(quantra_core STATIC
    src/app.cpp
    src/ipc.cpp
    src/thread_pool.cpp
    src/builtin_commands.cpp
    ${PLATFORM_SOURCES}
)

target_include_directories(quantra_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        src
)

if(UNIX AND NOT APPLE)
    target_include_directories(quantra_core PRIVATE ${GTK3_INCLUDE_DIRS} ${WEBKIT_INCLUDE_DIRS})
    target_compile_options(quantra_core PRIVATE ${GTK3_CFLAGS_OTHER} ${WEBKIT_CFLAGS_OTHER})
endif()

target_link_libraries(quantra_core
    PUBLIC
        nlohmann_json::nlohmann_json
    PRIVATE
        ${PLATFORM_LIBS}
)

if(MSVC)
    target_compile_options(quantra_core PRIVATE /W4)
    target_compile_definitions(quantra_core PRIVATE _CRT_SECURE_NO_WARNINGS)
elseif(UNIX OR APPLE)
    target_compile_options(quantra_core PRIVATE -Wall -Wextra)
endif()

# Sanitizers: -DQUANTRA_SANITIZE=address (MSVC supports address only;
# GCC/Clang also accept "address,undefined")
set(QUANTRA_SANITIZE "" CACHE STRING "Enable sanitizers: address | address,undefined")
if(QUANTRA_SANITIZE)
    if(MSVC)
        target_compile_options(quantra_core PRIVATE /fsanitize=address)
        target_link_options(quantra_core PUBLIC /fsanitize=address)
    else()
        target_compile_options(quantra_core PRIVATE -fsanitize=${QUANTRA_SANITIZE} -fno-omit-frame-pointer)
        target_link_options(quantra_core PUBLIC -fsanitize=${QUANTRA_SANITIZE})
    endif()
    message(STATUS "Quantra sanitizers enabled: ${QUANTRA_SANITIZE}")
endif()

# On Windows, copy WebView2Loader.dll to target directories if building executables
if(WIN32)
    function(quantra_copy_webview2_dll TARGET_NAME)
        get_property(wv2_dll GLOBAL PROPERTY QUANTRA_WEBVIEW2_DLL)
        if(NOT wv2_dll AND TARGET Microsoft::WebView2)
            get_target_property(wv2_dll Microsoft::WebView2 WEBVIEW2_DLL)
        endif()
        add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${wv2_dll}"
                "$<TARGET_FILE_DIR:${TARGET_NAME}>"
            COMMENT "Copying WebView2Loader.dll to output directory for ${TARGET_NAME}"
        )
    endfunction()

endif()

option(BUILD_EXAMPLES "Build Quantra examples" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples/hello_world)
endif()

option(BUILD_TESTS "Build Quantra smoke tests" ON)
if(BUILD_TESTS)
    add_executable(quantra_smoke_test tests/smoke_test.cpp)
    target_link_libraries(quantra_smoke_test PRIVATE quantra_core)
endif()
