add_executable(hello_world
    src/main.cpp
)

target_link_libraries(hello_world
    PRIVATE
        quantra_core
)

if(WIN32)
    quantra_copy_webview2_dll(hello_world)
endif()

# Copy ui directory next to executable for seamless standalone execution
add_custom_command(TARGET hello_world POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/ui"
        "$<TARGET_FILE_DIR:hello_world>/ui"
    COMMENT "Copying UI assets for hello_world"
)
