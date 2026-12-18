cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(VAGEDC15LoggerPatcher VAGEDC15Patch.cpp)

if(WIN32)
    target_sources(
        VAGEDC15LoggerPatcher
        PRIVATE
            VAGEDC15LoggerPatcher.rc
    )
endif()

target_include_directories(VAGEDC15LoggerPatcher PRIVATE .)
target_link_libraries(VAGEDC15LoggerPatcher PRIVATE VAGEDC15PatchCore vagedc15core VAGEDC15ChecksumCore)





