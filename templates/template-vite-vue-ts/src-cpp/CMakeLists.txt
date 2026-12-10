cmake_minimum_required(VERSION 3.25)
project({{PROJECT_NAME}} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Quantra framework — vendored locally, no downloads required
add_subdirectory(quantra)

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
