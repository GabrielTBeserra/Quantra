cmake_minimum_required(VERSION 3.25)
project(CppWebRender VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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
    )

    list(APPEND PLATFORM_LIBS
        Microsoft::WebView2
        user32
        gdi32
        ole32
        oleaut32
        shell32
        shlwapi
    )
elseif(APPLE)
    message(STATUS "Configuring for macOS (Cocoa + WKWebView)")
    enable_language(OBJCXX)

    list(APPEND PLATFORM_SOURCES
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
add_library(velox_core STATIC
    src/app.cpp
    src/ipc.cpp
    src/thread_pool.cpp
    ${PLATFORM_SOURCES}
)

add_library(cppwebrender_core ALIAS velox_core)

target_include_directories(velox_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        src
)

if(UNIX AND NOT APPLE)
    target_include_directories(velox_core PRIVATE ${GTK3_INCLUDE_DIRS} ${WEBKIT_INCLUDE_DIRS})
    target_compile_options(velox_core PRIVATE ${GTK3_CFLAGS_OTHER} ${WEBKIT_CFLAGS_OTHER})
endif()

target_link_libraries(velox_core
    PUBLIC
        nlohmann_json::nlohmann_json
    PRIVATE
        ${PLATFORM_LIBS}
)

# On Windows, copy WebView2Loader.dll to target directories if building executables
if(WIN32)
    function(velox_copy_webview2_dll TARGET_NAME)
        get_property(wv2_dll GLOBAL PROPERTY CPPWEBRENDER_WEBVIEW2_DLL)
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

    function(cppwebrender_copy_webview2_dll TARGET_NAME)
        velox_copy_webview2_dll(${TARGET_NAME})
    endfunction()
endif()

option(BUILD_EXAMPLES "Build CppWebRender examples" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples/hello_world)
endif()
