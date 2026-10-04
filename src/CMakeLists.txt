include(FetchContent)
FetchContent_Declare(vagedc15logger
    GIT_REPOSITORY https://github.com/moffa13/VAGEDC15Logger.git
    GIT_TAG main)
FetchContent_MakeAvailable(vagedc15logger)


add_library(VAGEDC15PatchCore STATIC
	../common/src/VIN.c
	Core/H86Interpreter.cpp
	EDC15/EDC15FilePatch.cpp
	Core/BitArithmetics.cpp)

target_include_directories(VAGEDC15PatchCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(VAGEDC15PatchCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../common/include)

target_link_libraries(VAGEDC15PatchCore PRIVATE vagedc15loggercore)