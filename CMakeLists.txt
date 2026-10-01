cmake_minimum_required(VERSION 3.20)
project(VAGEDC15Logger LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_subdirectory(src)
add_subdirectory(app)

include(CTest)
if(BUILD_TESTING)
	add_subdirectory(tests)
endif()
