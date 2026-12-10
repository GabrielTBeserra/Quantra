cmake_minimum_required(VERSION 3.25)
project({{PROJECT_NAME}} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Check if CppWebRender is parent repository (monorepo mode)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../CMakeLists.txt")
    get_filename_component(CPPWEBRENDER_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
    if(NOT TARGET cppwebrender_core)
        add_subdirectory("${CPPWEBRENDER_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/cppwebrender_build" EXCLUDE_FROM_ALL)
    endif()
else()
    include(FetchContent)
    FetchContent_Declare(
        cppwebrender
        GIT_REPOSITORY https://github.com/gabriel/CppWebRender.git
        GIT_TAG main
    )
    FetchContent_MakeAvailable(cppwebrender)
endif()

add_executable({{PROJECT_NAME}}
    main.cpp
)

target_link_libraries({{PROJECT_NAME}}
    PRIVATE
        cppwebrender_core
)

if(WIN32)
    cppwebrender_copy_webview2_dll({{PROJECT_NAME}})
endif()
