add_test(NAME ${PROJECT_NAME}StreamingApiLint
    COMMAND ${CMAKE_COMMAND}
        -DPLUGIN_NAME=${PROJECT_NAME}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/StreamingApiLint.cmake")
set_tests_properties(${PROJECT_NAME}StreamingApiLint PROPERTIES LABELS "lint;streaming;${PROJECT_NAME}")