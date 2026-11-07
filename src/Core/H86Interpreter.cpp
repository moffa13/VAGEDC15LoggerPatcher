#include "H86Interpreter.h"
#include <vagedc15/Logging/Logger.h>
#include <fstream>
#include <optional>
#include <format>
#include <stdexcept>
#include <vector>
#include <cstdint>

H86Interpreter::H86Interpreter(std::filesystem::path path) : _path(std::move(path)) {}

std::vector<WrittenRange> H86Interpreter::apply(std::vector<uint8_t>& flash, OffsetType ot, size_t offset, std::optional<uint8_t> blankByte)
{

	// : 02 0000 02 8000 7C
	// : 0E E000 00 3E91C70A5DF268B4FFFFFFFFFFFF 0D

	std::fstream f{ _path, std::ios::in };

	if (!f) {
		throw std::runtime_error{"Cannot open Hex file"};
	}

	bool fileEnded{ false };
	std::string line{};
	size_t lineN{ 1 };

	uint32_t baseAddress = 0x00000000;

	std::vector<WrittenRange> wr;

	while (std::getline(f, line)) {

		auto pos = line.find(':');
		
		if (pos == std::string::npos) {
			lineN++;
			continue;
		}
		
		size_t initialOffset = pos + 1;

		if (fileEnded) {
			throw std::runtime_error{ "File was closed, no additional lines are permitted" };
		}

		uint8_t calculatedChecksum{ 0 };
		uint8_t checksum;
		uint8_t size;
		uint32_t addr;
		uint8_t recType;
		std::vector<uint8_t> data;

		parse(line, initialOffset, initialOffset + 2, size, lineN);

		if (line.size() < initialOffset + 10 + size * 2)
			throw std::runtime_error{ std::format("Line {} is too small for the contents it's supposed to have", lineN) };

		parse(line, initialOffset + 2, initialOffset + 6, addr, lineN);
		parse(line, initialOffset + 6, initialOffset + 8, recType, lineN);
		parse(line, initialOffset + 8 + size * 2, initialOffset + 10 + size * 2, checksum, lineN);

		calculatedChecksum += size;
		calculatedChecksum += (addr >> 8) & 0xFF;
		calculatedChecksum += addr & 0xFF;
		calculatedChecksum += recType;

		addr += baseAddress;
		

		data.reserve(size);

		for (uint8_t i{ 0 }; i < size; ++i) {
			uint8_t d;
			size_t base = initialOffset + 8 + i * 2;
			parse(line, base, base + 2, d, lineN);
			data.push_back(d);
			calculatedChecksum += d;
		}
		
		calculatedChecksum = ~calculatedChecksum + 1;
		if (calculatedChecksum != checksum) {
			throw std::runtime_error{ std::format("Checksum at line {} is incorrect, got {:02X} but expected {:02X}", lineN, checksum, calculatedChecksum) };
		}

		bool write{ false };

		switch (recType) {
			case 0x00:
				write = true;
				break;
			case 0x01:
				fileEnded = true;
				break;
			case 0x02:
				if (size != 2) throw std::runtime_error{ std::format("Error at line {} : Record type 02 needs 2 bytes of data", lineN) };
				baseAddress = (data[0] << 8 | data[1]) << 4;
				break;
			case 0x03:
			case 0x04:
			case 0x05:
				throw std::runtime_error{ std::format("H86 record type 0x{:02X} not implemented", recType) };
			default:
				throw std::runtime_error{ std::format("Unknown H86 record type 0x{:02X}", recType)};
		}

		if (write) {
			size_t finalOffset = ot == OffsetType::OFFSET_POSITIVE ? addr + offset : addr - offset;
			if ((ot == OffsetType::OFFSET_NEGATIVE && offset > addr)
				|| finalOffset + data.size() > flash.size()
			)
				throw std::runtime_error{ std::format("[H86Interpreter] Writing out of bounds of memory 0x{:05X} at line {}",  finalOffset, lineN) };
			if (blankByte) {
				auto begin = flash.begin() + finalOffset;
				auto it = std::find_if(begin, begin + data.size(),
					[b = *blankByte](uint8_t v) { return v != b; }
				);
				if (it != begin + data.size())
					throw std::runtime_error{ std::format(
						"Found non-empty data at 0x{:05X} (0x{:02X} instead of 0x{:02X})",
						finalOffset + (it - begin), *it, *blankByte) };
			}
			wr.push_back({finalOffset, data.size()});
			std::copy(data.begin(), data.end(), flash.begin() + finalOffset);
			Logger::trace("[H86Interpreter] writing at offset 0x{:05X}", finalOffset);
		}
		lineN++;
	}

	return mergeWrittenRanges(std::move(wr));

}

/// <summary>
/// Merge the whole ranges in few bigger contiguous ones
/// Necessary because compilers, etc have a limit (for keil it's 16 bytes)
/// </summary>
/// <param name="wr"></param>
/// <returns></returns>
std::vector<WrittenRange> H86Interpreter::mergeWrittenRanges(std::vector<WrittenRange> wr)
{

	if (wr.size() <= 1) return wr;

	std::vector<WrittenRange> merged;
	merged.reserve(wr.size());

	// Sort the offsets
	std::sort(wr.begin(), wr.end(), [](const WrittenRange& a, const WrittenRange& b) {
		return a.offset < b.offset;
	});

	WrittenRange curr = wr[0];
	for (size_t i{ 1 }; i < wr.size(); i++) {
	
		const WrittenRange& next = wr[i];

		if (curr.offset + curr.size == next.offset) { // Contiguous
			curr.size += next.size;
		}
		else if(curr.offset + curr.size < next.offset){ // New segment
			merged.push_back(curr);
			curr = next;
		}else { // Overlap
			throw std::runtime_error{"Memory overlap, not implemented/allowed"};
		}
	}

	merged.push_back(curr);

	return merged;
}

