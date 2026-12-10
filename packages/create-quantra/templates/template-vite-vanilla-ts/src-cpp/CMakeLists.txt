cmake_minimum_required(VERSION 3.25)
project({{PROJECT_NAME}} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static MSVC runtime — packaged exe runs on clean Windows installs
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Quantra framework — vendored locally, no framework downloads required.
# (Only the Microsoft WebView2 SDK is fetched via NuGet on first Windows build.)
add_subdirectory(quantra)

add_executable({{PROJECT_NAME}}
    main.cpp
)

# Windows app manifest (DPI awareness, common-controls v6) + VERSIONINFO + icon.
# RC include path lets app.rc resolve "res/app.ico" from any build dir.
if(WIN32)
    set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} /i\"${CMAKE_CURRENT_SOURCE_DIR}\"")
    target_sources({{PROJECT_NAME}} PRIVATE res/app.rc res/app.manifest)
endif()

target_link_libraries({{PROJECT_NAME}}
    PRIVATE
        quantra_core
)

if(MSVC)
    target_compile_options({{PROJECT_NAME}} PRIVATE /W4)
    target_compile_definitions({{PROJECT_NAME}} PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(WIN32)
    quantra_copy_webview2_dll({{PROJECT_NAME}})
endif()
