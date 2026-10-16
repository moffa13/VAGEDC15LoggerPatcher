add_library(VAGEDC15PatchCore STATIC
	../common/src/VIN.c
	Core/H86Interpreter.cpp
	EDC15/EDC15FilePatch.cpp
	Core/BitArithmetics.cpp)

target_include_directories(VAGEDC15PatchCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(VAGEDC15PatchCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../common/include)

target_link_libraries(VAGEDC15PatchCore PRIVATE vagedc15core VAGEDC15ChecksumCore)