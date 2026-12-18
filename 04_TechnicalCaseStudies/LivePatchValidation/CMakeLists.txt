cmake_minimum_required(VERSION 3.20)
project(LivePatchValidation LANGUAGES CXX)

add_executable(live_patch_demo demo.cpp)
target_compile_features(live_patch_demo PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(live_patch_demo PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(live_patch_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()
