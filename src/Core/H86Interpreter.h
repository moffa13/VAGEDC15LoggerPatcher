#pragma once

#include "Core/ByteRange.h"

#include <filesystem>
#include <charconv>
#include <string_view>
#include <stdexcept>
#include <vector>
#include <format>
#include <cstdint>

class H86Interpreter {
public:
	enum class OffsetType {
		OFFSET_NEGATIVE,
		OFFSET_POSITIVE
	};
	H86Interpreter(std::filesystem::path path);
	std::vector<WrittenRange> apply(std::vector<uint8_t>& flash, OffsetType ot = OffsetType::OFFSET_POSITIVE, size_t offset = 0, std::optional<uint8_t> blankByte = std::nullopt);
private:
	template<typename N>
	static void parse(std::string_view str, size_t start, size_t end, N& number, size_t lineN);
	std::vector<WrittenRange> mergeWrittenRanges(std::vector<WrittenRange> wr);
	std::filesystem::path _path;
};

template<typename N>
void H86Interpreter::parse(std::string_view str, size_t start, size_t end, N& number, size_t lineN)
{
	unsigned int tmp;
	auto [ptr, errc] = std::from_chars(str.data() + start, str.data() + end, tmp, 16);
	if (errc != std::errc{} || ptr != str.data() + end)
		throw std::runtime_error{ std::format("An error occured while parsing Hex86 data at line {}", lineN) };
	if (tmp > std::numeric_limits<N>::max())
		throw std::runtime_error{ std::format("Value out of range at line {}", lineN) };
	number = static_cast<N>(tmp);
}
