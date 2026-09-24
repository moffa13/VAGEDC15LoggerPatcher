#pragma once

#include "EDC15/EDC15File.h"

#include <array>

class EDC15FilePatch : public EDC15File {
public:
	struct HookSite {
		size_t hookPosition;
		size_t nextHandlerAddr;
		size_t overWrittenCmpJmpAddr;
		size_t defaultTargetAddr;
	};

	using EDC15File::EDC15File;
	void patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin, size_t patchAddress);

private:
	size_t relativeJumpToAddr(size_t jumpAddr) const;
	static std::array<uint8_t, 4> buildJmps(size_t ecuAddress);
	void writeAt(size_t offset, std::span<const uint8_t> bytes);
	HookSite findHookSite() const;
	void findKWP2000TimingsP();
};