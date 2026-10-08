#pragma once

#include "EDC15/EDC15File.h"
#include "Core/ByteRange.h"
#include "patch_preprocessor.h"

#include <array>
#include <map>
#include <filesystem>
#include <cstdint>


class EDC15FilePatch : public EDC15File {
public:
	struct HookSite {
		size_t hookPosition;
		size_t nextHandlerAddr;
		size_t overWrittenCmpJmpAddr;
		size_t defaultTargetAddr;
	};

	struct ChecksumResult {
		size_t fixNeeded;
		size_t validChecksumBlocks;
		uint32_t sum;
	};

	using EDC15File::EDC15File;
	void patchKWP2000CustomHandler(
		const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin, 
		size_t patchAddress, std::string_view vin, bool shouldChecksum = true, bool dryRun = false
	);
	HookSite findHookSite() const;
	REPLACE_BLOCK findEssentialsForHandler() const;
	std::string romInfos() const;
	std::map<uint16_t, uint16_t> getMessageToRamAddrFromMap();
	void writeVagMessagesToFile(const std::filesystem::path& path);
	size_t checksumV2002();
	size_t checksumTDI41();
	size_t checksumTDI41V2();
	size_t checksum();
private:
	static void encryptEssentials(uint32_t h, REPLACE_BLOCK& essentials);
	size_t findUniquePattern(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	size_t findPatternsInBounds(const std::vector<PatternByte>& pat, std::span<const WrittenRange> acceptedRanges);
	size_t findPatternsInBounds(std::string_view pattern, std::span<const WrittenRange> acceptedRanges);
	size_t relativeJumpToAddr(size_t jumpAddr) const;
	size_t segmentJumpToAddr(size_t jumpAddr) const;
	uint16_t getOperandUint16(size_t jumpAddr) const;
	static std::array<uint8_t, 4> buildJmps(size_t ecuAddress);
	void writeAt(size_t offset, std::span<const uint8_t> bytes);
	void replaceOriginaljumpsInCustomhandler(const HookSite& hs, const std::vector<WrittenRange>& wr);
	void writeEssentials(size_t magicPos, const REPLACE_BLOCK& essentials);
	ChecksumResult checkAndFixChecksum(uint32_t seed, size_t start, size_t stop, uint32_t result);

	void findKWP2000TimingsP();
	size_t SID81HandlerComparison() const;
	size_t SID81Calls(size_t sid81CmpAddr) const;

	uint32_t correction(uint32_t seed, size_t start, size_t stop, uint32_t result);
	uint32_t checksum(uint32_t seed, size_t start, size_t stop);
	
};