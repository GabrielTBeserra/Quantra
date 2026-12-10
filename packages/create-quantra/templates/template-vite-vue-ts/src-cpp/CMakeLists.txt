cmake_minimum_required(VERSION 3.25)
project({{PROJECT_NAME}} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Check if Quantra is parent repository (monorepo mode)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../CMakeLists.txt")
    get_filename_component(QUANTRA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
    if(NOT TARGET quantra_core)
        add_subdirectory("${QUANTRA_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/quantra_build" EXCLUDE_FROM_ALL)
    endif()
else()
    include(FetchContent)
    FetchContent_Declare(
        quantra
        GIT_REPOSITORY https://github.com/GabrielTBeserra/Quantra.git
        GIT_TAG main
    )
    FetchContent_MakeAvailable(quantra)
endif()

add_executable({{PROJECT_NAME}}
    main.cpp
)

target_link_libraries({{PROJECT_NAME}}
    PRIVATE
        quantra_core
)

if(WIN32)
    quantra_copy_webview2_dll({{PROJECT_NAME}})
endif()
