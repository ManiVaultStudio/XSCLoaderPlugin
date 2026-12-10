find_package(GTest CONFIG QUIET)
set(INSTALL_GTEST OFF CACHE BOOL "Disable installing test-only GoogleTest dependencies" FORCE)
set(INSTALL_GMOCK OFF CACHE BOOL "Disable installing test-only GoogleMock dependencies" FORCE)

if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2)
    FetchContent_MakeAvailable(googletest)
endif()

foreach(_gtest_target IN ITEMS gtest gtest_main gmock gmock_main)
    if(TARGET ${_gtest_target})
        set_target_properties(${_gtest_target} PROPERTIES FOLDER "CoreDependencies/GoogleTest")
    endif()
endforeach()

add_executable(${PROJECT_NAME}StreamingApiGTest StreamingPointDataApiGTest.cpp)
target_include_directories(${PROJECT_NAME}StreamingApiGTest PRIVATE "${ManiVault_INCLUDE_DIR}")
target_compile_features(${PROJECT_NAME}StreamingApiGTest PRIVATE cxx_std_20)
target_link_libraries(${PROJECT_NAME}StreamingApiGTest PRIVATE ManiVault::Core ManiVault::PointData GTest::gtest_main)
add_test(NAME ${PROJECT_NAME}StreamingApiGTest COMMAND ${PROJECT_NAME}StreamingApiGTest)
set_tests_properties(${PROJECT_NAME}StreamingApiGTest PROPERTIES LABELS "unit;streaming;${PROJECT_NAME}")
set_target_properties(${PROJECT_NAME}StreamingApiGTest PROPERTIES FOLDER "Tests/${PROJECT_NAME}")
add_test(NAME ${PROJECT_NAME}StreamingApiLint
    COMMAND ${CMAKE_COMMAND}
        -DPLUGIN_NAME=${PROJECT_NAME}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/StreamingApiLint.cmake")
set_tests_properties(${PROJECT_NAME}StreamingApiLint PROPERTIES LABELS "lint;streaming;${PROJECT_NAME}")
