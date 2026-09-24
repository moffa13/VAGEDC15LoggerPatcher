cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(vagedc15logger
    GIT_REPOSITORY https://github.com/moffa13/VAGEDC15Logger.git
    GIT_TAG main)
FetchContent_MakeAvailable(vagedc15logger)

add_executable(VAGEDC15Patch
	common/src/VIN.c
	src/VAGEDC15Patch.cpp 
	src/Core/H86Interpreter.cpp
	src/EDC15/EDC15FilePatch.cpp
)


target_include_directories(VAGEDC15Patch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(VAGEDC15Patch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common/include)

target_link_libraries(VAGEDC15Patch PRIVATE vagedc15loggercore)





