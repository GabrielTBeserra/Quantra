cmake_minimum_required(VERSION 3.25)
project({{PROJECT_NAME}} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Check if Velox is parent repository (monorepo mode)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../CMakeLists.txt")
    get_filename_component(VELOX_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
    if(NOT TARGET velox_core)
        add_subdirectory("${VELOX_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/velox_build" EXCLUDE_FROM_ALL)
    endif()
else()
    include(FetchContent)
    FetchContent_Declare(
        velox
        GIT_REPOSITORY https://github.com/gabriel/velox.git
        GIT_TAG main
    )
    FetchContent_MakeAvailable(velox)
endif()

add_executable({{PROJECT_NAME}}
    main.cpp
)

target_link_libraries({{PROJECT_NAME}}
    PRIVATE
        velox_core
)

if(WIN32)
    velox_copy_webview2_dll({{PROJECT_NAME}})
endif()
