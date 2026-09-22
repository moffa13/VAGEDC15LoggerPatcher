#pragma once

#include "EDC15/EDC15File.h"

class EDC15FilePatch : public EDC15File {
public:
	void findKWP2000TimingsP();
	void patchFileSegmentJump(const std::filesystem::path& path, std::vector<uint8_t> patch, size_t patchAddress, std::vector<uint8_t> padding, size_t callingAddress);
	void patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin);
	void writeCustomLoggerToFile();
};