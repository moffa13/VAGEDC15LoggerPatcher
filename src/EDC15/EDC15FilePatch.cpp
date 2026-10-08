#include "EDC15FilePatch.h"
#include "Core/H86Interpreter.h"
#include "patch_preprocessor.h"
#include "Logging/Logger.h"
#include "VIN.h"

#include <array>
#include <optional>
#include <cstring>
#include <fstream>
#include <tuple>
#include "Core/BitArithmetics.h"

namespace {
    // C166 instruction lengths, used when walking the SID dispatch table
    constexpr size_t CMPB_REG_DATA8_LEN = 4;   // cmpb rl4, #XXh  --> 47 F8 XX 00
    constexpr size_t JMPR_LEN = 2;   // jmpr cc, rel    --> XD XX
    constexpr size_t JMPS_LEN = 4;   // jmps seg, addr  --> FA SS LL HH
    constexpr size_t CALLS_LEN = 4;   // calls seg, addr --> DA SS LL HH
    constexpr size_t OPERAND16_INSTR_LEN = 4;  // <op> <op> LL HH
}

void EDC15FilePatch::findKWP2000TimingsP() {
    // Yet to be done, unnecessary to make it work

    /*auto movE404 = findPatterns("46 XX 2E 00 ED XX", 0);
    int t = 0xFF;*/
}

/// <summary>
/// Finds a pattern. The pattern must be found and unique.
/// </summary>
/// <param name="pattern"></param>
/// <param name="from"></param>
/// <param name="to"></param>
/// <param name="dir"></param>
/// <returns>The offset of the unique pattern found</returns>
/// <exception cref="std::runtime_error">Thrown if the pattern is missing or ambiguous.</exception>
size_t EDC15FilePatch::findUniquePattern(std::string_view pattern, size_t from, std::optional<size_t> to, SearchDirection dir) const {
    auto patterns = findPatterns(pattern, from, to, dir);
    if (patterns.empty()) {
        throw std::runtime_error{ "Pattern for hook was not found" };
    }
    else if (patterns.size() > 1) {
        throw std::runtime_error{ "More than one pattern for hook was found, cannot proceed" };
    }

    return patterns[0];
}

/// <summary>
/// Locates the head of the no-session SID dispatch table, i.e. the
/// "cmpb rl4, #81h" that tests for StartCommunication.
/// </summary>
/// <returns>Flash offset of the cmpb opcode.</returns>
/// <exception cref="std::runtime_error">Thrown if the pattern is missing or ambiguous.</exception>
size_t EDC15FilePatch::SID81HandlerComparison() const {
    // cmpb    rl4, #81h --> 47 F8 81 00
    // jmpr    cc_Z, XX  --> 2D XX
    // cmpb    rl4, #1h  --> 49 81
    return findUniquePattern("47 F8 81 00 2D XX 49 81", 0);
}

/// <summary>
/// Resolves the target of the jmpr that follows the SID 0x81 comparison.
/// </summary>
/// <param name="sid81CmpAddr">Flash offset of the cmpb, as returned by SID81HandlerComparison().</param>
/// <returns>Flash offset of the SID 0x81 handler.</returns>
size_t EDC15FilePatch::SID81Calls(size_t sid81CmpAddr) const {
    return relativeJumpToAddr(sid81CmpAddr + CMPB_REG_DATA8_LEN);
}

/// <summary>
/// Finds where the hook jmps will be written, and resolves everything the
/// overwritten bytes currently encode, since the grafted handler has to take
/// those branches over.
/// </summary>
EDC15FilePatch::HookSite EDC15FilePatch::findHookSite() const {

    size_t SID81HandlerCMPAddr = SID81HandlerComparison();
    size_t SID81CallsAddr = SID81Calls(SID81HandlerCMPAddr);

    // Walk back from the SID 0x81 handler to the last "cmpb rl4, #XXh" of the table
    auto lastCmpPattern = findPattern("47 F8", SID81CallsAddr, SID81HandlerCMPAddr, SearchDirection::Backward);

    if (!lastCmpPattern)
        throw std::runtime_error{ "Cannot find last cmpb, this error is unlikely to happen" };

    size_t lastCmpPos = *lastCmpPattern;

    size_t lastRelativeJMPAddr = lastCmpPos + CMPB_REG_DATA8_LEN;
    size_t caseDefaultRelativeJMPAddr = lastRelativeJMPAddr + JMPR_LEN;

    HookSite hookSite;
    hookSite.hookPosition = lastCmpPos;
    hookSite.nextHandlerAddr = relativeJumpToAddr(SID81CallsAddr + CALLS_LEN);
    hookSite.overWrittenCmpJmpAddr = relativeJumpToAddr(lastRelativeJMPAddr);
    hookSite.defaultTargetAddr = relativeJumpToAddr(caseDefaultRelativeJMPAddr);

    return hookSite;
}

/// <summary>
/// Resolves the ECU-specific RAM addresses the grafted handler needs, by
/// following the original code from the SID 0x81 handler.
/// </summary>
REPLACE_BLOCK EDC15FilePatch::findEssentialsForHandler() const {

    REPLACE_BLOCK essentials{};

    size_t SID81callsPointingAddr = segmentJumpToAddr(SID81Calls(SID81HandlerComparison()));

    size_t jmp1PointingAddr = relativeJumpToAddr(SID81callsPointingAddr + CALLS_LEN);
    essentials.rx_ptr = getOperandUint16(jmp1PointingAddr);

    auto movb83Addr = findUniquePattern("E7 F8 83 00", jmp1PointingAddr, jmp1PointingAddr + 0x90);
    ///throw std::runtime_error{ "Unable to find the tx ptr" };

    essentials.tx_ptr = getOperandUint16(movb83Addr + OPERAND16_INSTR_LEN);
    essentials.tx_end = essentials.tx_ptr + 2;

    // mov     r2, word_XXXX   <-- tx_ptr
    // movb    [r2 + 1], rl5
    // movb    rl4, word_XXXX  <-- ecu_src
    auto ECUSrcAddr = findUniquePattern("F2 F2 XX XX E4 A2 01 00", movb83Addr, movb83Addr + 0x40);
    ///throw std::runtime_error{ "Unable to find the ecu_src pattern" };

    essentials.ecu_src = getOperandUint16(ECUSrcAddr + 8);

    return essentials;
}

/// <summary>
/// Searches a pattern, but only inside the given ranges. Used to make sure a
/// match belongs to code this tool wrote, not to the original ROM.
/// Pattern must exist and be unique, otherwise it's an error
/// </summary>
/// <param name="pattern"></param>
/// <param name="acceptedRanges"></param>
/// <returns></returns>
size_t EDC15FilePatch::findPatternsInBounds(std::string_view pattern, std::span<const WrittenRange> acceptedRanges)
{
    auto pat = parsePattern(pattern);
    return findPatternsInBounds(pat, acceptedRanges);
}

/// <summary>
/// Searches a pattern, but only inside the given ranges. Used to make sure a
/// match belongs to code this tool wrote, not to the original ROM.
/// </summary>
size_t EDC15FilePatch::findPatternsInBounds(const std::vector<PatternByte>& pat, std::span<const WrittenRange> acceptedRanges)
{
    std::vector<size_t> acceptedFoundPatterns;

    for (const auto& r : acceptedRanges) {
        auto foundPatterns = findPatterns(pat, r.offset, r.offset + r.size);
        acceptedFoundPatterns.insert(acceptedFoundPatterns.end(), foundPatterns.begin(), foundPatterns.end());
    }

    if (acceptedFoundPatterns.size() != 1)
        throw std::runtime_error{"Finding matching pattern inside bounds either returned an empty list or is not unique"};

    return acceptedFoundPatterns[0];
}

/// <summary>
/// Resolves the target of a 2-byte relative jump (JMPR).
/// The displacement is a signed 8-bit word count, relative to the next instruction.
/// </summary>
/// <param name="jumpAddr">Flash offset of the JMPR opcode.</param>
/// <returns>Flash offset the jump targets.</returns>
/// <exception cref="std::runtime_error">
/// Thrown if the instruction is truncated, or if the target falls outside the flash.
/// </exception>
size_t EDC15FilePatch::relativeJumpToAddr(size_t jumpAddr) const {
    if (jumpAddr + JMPR_LEN > _flash.size())
        throw std::runtime_error{ std::format(
            "Truncated JMPR at 0x{:05X}: instruction extends past end of flash", jumpAddr) };

    int8_t displacement = static_cast<int8_t>(_flash[jumpAddr + 1]);
    ptrdiff_t target = static_cast<ptrdiff_t>(jumpAddr) + static_cast<ptrdiff_t>(JMPR_LEN) + 2 * static_cast<ptrdiff_t>(displacement);

    if (target < 0 || static_cast<size_t>(target) >= _flash.size())
        throw std::runtime_error{ std::format(
            "JMPR at 0x{:05X} targets 0x{:X}, outside the flash", jumpAddr, target) };

    return static_cast<size_t>(target);
}

/// <summary>
/// Resolves the target of a 4-byte segment jump/call (JMPS/CALLS) into a flash offset.
/// Layout at jumpAddr: opcode, segment, offset low, offset high (offset is little-endian).
/// </summary>
/// <param name="jumpAddr">Flash offset of the instruction's opcode byte.</param>
/// <returns>Flash offset the instruction targets.</returns>
/// <exception cref="std::runtime_error">
/// Thrown if the instruction is truncated, or if the target falls outside the flash.
/// </exception>
size_t EDC15FilePatch::segmentJumpToAddr(size_t jumpAddr) const {
    if (jumpAddr + JMPS_LEN > _flash.size())
        throw std::runtime_error{ std::format(
            "Truncated JMPS/CALLS at 0x{:05X}: instruction extends past end of flash", jumpAddr) };

    uint8_t  segment = _flash[jumpAddr + 1];
    uint16_t offset = static_cast<uint16_t>(_flash[jumpAddr + 3] << 8 | _flash[jumpAddr + 2]);
    size_t   ecuAddr = static_cast<size_t>(segment) << 16 | offset;

    if (ecuAddr < EDC15File::flashToECUOffset)
        throw std::runtime_error{ std::format(
            "JMPS/CALLS at 0x{:05X} targets ECU address 0x{:05X}, below flash base 0x{:05X}",
            jumpAddr, ecuAddr, EDC15File::flashToECUOffset) };

    size_t fileOffset = ecuAddr - EDC15File::flashToECUOffset;

    if (fileOffset >= _flash.size())
        throw std::runtime_error{ std::format(
            "JMPS/CALLS at 0x{:05X} targets ECU address 0x{:05X}, past end of flash",
            jumpAddr, ecuAddr) };

    return fileOffset;
}

/// <summary>
/// Reads the little-endian 16-bit operand of a 4-byte instruction, i.e. its last
/// two bytes. Used to recover the RAM address an instruction references.
/// </summary>
/// <param name="instrAddr">Flash offset of the instruction's opcode byte.</param>
/// <returns>The 16-bit operand.</returns>
/// <exception cref="std::runtime_error">Thrown if the instruction is truncated.</exception>
uint16_t EDC15FilePatch::getOperandUint16(size_t instrAddr) const {
    if (instrAddr + OPERAND16_INSTR_LEN > _flash.size())
        throw std::runtime_error{ std::format(
            "Truncated instruction at 0x{:05X}: operand extends past end of flash", instrAddr) };

    return static_cast<uint16_t>(_flash[instrAddr + 3] << 8 | _flash[instrAddr + 2]);
}

/// <summary>
/// Builds the bytes of a C166 jmps instruction targeting an ECU address.
/// It generates the segment and adds the offset.
/// </summary>
std::array<uint8_t, 4> EDC15FilePatch::buildJmps(size_t ecuAddress)
{
    std::array<uint8_t, 4> instruction{};

    instruction[0] = 0xFA;                                    // jmps
    instruction[1] = static_cast<uint8_t>(ecuAddress >> 16);  // segment in ecu
    instruction[2] = static_cast<uint8_t>(ecuAddress);        // offset low
    instruction[3] = static_cast<uint8_t>(ecuAddress >> 8);   // offset high

    return instruction;
}

void EDC15FilePatch::writeAt(size_t offset, std::span<const uint8_t> bytes) {
    if (offset + bytes.size() > _flash.size())
        throw std::runtime_error{ "The patch address is outside of the EDC15 flash bounds" };
    std::copy(bytes.begin(), bytes.end(), _flash.begin() + offset);
}

void EDC15FilePatch::replaceOriginaljumpsInCustomhandler(const HookSite& hs, const std::vector<WrittenRange>& wr) {

    // These are the jmpr that are moved into our handler and turned into jmps
    auto overWrittenCmpNewJmpAddr = findPatternsInBounds("FA AA 01 FF", wr);
    auto defaultTargetNewJmpAddr = findPatternsInBounds("FA BB 02 FF", wr);
    auto nextHandlerNewJmpAddr = findPatternsInBounds("FA CC 03 FF", wr);

    writeAt(overWrittenCmpNewJmpAddr, buildJmps(hs.overWrittenCmpJmpAddr + EDC15File::flashToECUOffset));
    writeAt(defaultTargetNewJmpAddr, buildJmps(hs.defaultTargetAddr + EDC15File::flashToECUOffset));
    writeAt(nextHandlerNewJmpAddr, buildJmps(hs.nextHandlerAddr + EDC15File::flashToECUOffset));
}

void EDC15FilePatch::writeEssentials(size_t magicPos, const REPLACE_BLOCK& essentials){

    const size_t offset = magicPos + REPLACE_BLOCK_MAGIC_SIZE;
    const size_t size = sizeof(essentials) - REPLACE_BLOCK_MAGIC_SIZE;

    if (offset + size > _flash.size()) {
        throw std::runtime_error{"Writing out of bounds while overwriting FCONST data"};
    }

    std::memcpy(
        _flash.data() + offset,
        reinterpret_cast<const uint8_t*>(&essentials) + REPLACE_BLOCK_MAGIC_SIZE,
        size
    );

}

void EDC15FilePatch::encryptEssentials(uint32_t h, REPLACE_BLOCK& essentials) {
    essentials.tx_ptr ^= k8(h, TX_PTR_UID);
    //essentials.tx_end ^= k8(h, 1);
    essentials.rx_ptr ^= k8(h, RX_PTR_UID);
    essentials.var_buffer ^= k8(h, VAR_BUFFER_UID);
    //essentials.ecu_src ^= k8(h, 1);
}

void EDC15FilePatch::patchKWP2000CustomHandler(
    const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin, size_t patchAddress, std::string_view vin, bool shouldChecksum, bool dryRun
)
{
    if (vin.size() != 17) {
        throw std::runtime_error{"VIN is wrong"};
    }


    auto h = fnv1a(reinterpret_cast<const uint8_t*>(vin.data()), 17, 0);

    auto site = findHookSite();

    H86Interpreter h86Interpreter{ handlerBin };
    std::vector<WrittenRange> wr = h86Interpreter.apply(
        _flash, H86Interpreter::OffsetType::OFFSET_NEGATIVE, EDC15File::flashToECUOffset, 0xC3
    );

    REPLACE_BLOCK essentials = findEssentialsForHandler();

    // Manually set constants for the C166 cpu
    essentials.var_buffer = 0xD6E0;
    essentials.max_read_ram = 60;
    essentials.vin_addr = 0xC940;
    essentials.tx_i = 0xC82A;

    encryptEssentials(h, essentials);

    // Find the magic in the custom handler, within the ranges we just wrote
    std::array<uint8_t, REPLACE_BLOCK_MAGIC_SIZE> magic{ REPLACE_BLOCK_MAGIC };
    auto magicPos = findPatternsInBounds(containerToPatternByte(magic), wr);

    replaceOriginaljumpsInCustomhandler(site, wr);

    writeEssentials(magicPos, essentials);

    // Write the main jump to our handler
    writeAt(site.hookPosition, buildJmps(patchAddress));

    // Add some padding to be clean
    std::array<uint8_t, 4> padding{ 0xCC, 0x00, 0xCC, 0x00 };
    writeAt(site.hookPosition + JMPS_LEN, padding);

    Logger::info("Successfully patched the file with the custom handler");

    if (!dryRun) {

        if (shouldChecksum)
            checksum();
        
        writeFile(finalFile, _flash);
    }
        
}

std::string EDC15FilePatch::romInfos() const
{
    auto site = findHookSite();
    REPLACE_BLOCK essentials = findEssentialsForHandler();

    return std::format(
        "HookSite:\n"
        "  hookPosition:          0x{:X}\n"
        "  nextHandlerAddr:       0x{:X}\n"
        "  overWrittenCmpJmpAddr: 0x{:X}\n"
        "  defaultTargetAddr:     0x{:X}\n"
        "\n"
        "REPLACE_BLOCK:\n"
        "  tx_ptr:                0x{:04X}\n"
        "  tx_end:                0x{:04X}\n"
        "  rx_ptr:                0x{:04X}\n"
        "  ecu_src:               0x{:04X}",

        site.hookPosition,
        site.nextHandlerAddr,
        site.overWrittenCmpJmpAddr,
        site.defaultTargetAddr,

        essentials.tx_ptr,
        essentials.tx_end,
        essentials.rx_ptr,
        essentials.ecu_src
    );
}

// Find the most important map that maps VAG message number to ram address
std::map<uint16_t, uint16_t> EDC15FilePatch::getMessageToRamAddrFromMap() {
    std::map<uint16_t, uint16_t> messageLink;
    size_t startOffset{ 0 };


    auto potentialPositions = findPatterns("XX XX 04 00 05 00 0B 00 0C", startOffset);

    for (auto pos : potentialPositions) {

        // Map size is a word so should be on an even address
        if (pos % 2 != 0) { startOffset = pos + 1; continue; }

        const size_t posWord = pos / 2;
        size_t mapSize = readWordAligned(posWord);

        if (mapSize < 512 && _sizeAsWord >= posWord + 1 + mapSize * 2) {
            for (size_t i{ posWord + 1 }; i < posWord + mapSize + 1; ++i) {
                messageLink[readWordAligned(i)] = readWordAligned(i + mapSize);
            }
            return messageLink;
        }
        startOffset = pos + 1;
    }

    throw std::logic_error{ "No candidate for VAG message number translation found" };

}

size_t EDC15FilePatch::checksum(std::optional<std::filesystem::path> path)
{

    auto type = getChecksumType();

    ChecksumResult result{};
    std::string algorithmUsed{};

    if (type == ChecksumTYPE::TDI2002) {
        result = checksumV2002();
        algorithmUsed = "VAGTDI_V2002";
    }
    else if (type == ChecksumTYPE::TDI41) {
        result = checksumTDI41();
        algorithmUsed = "VAGTDI_V41";
    }
    else if (type == ChecksumTYPE::TDI41V2) {
        result = checksumTDI41V2();
        algorithmUsed = "VAGTDI_V41_V2";
    }
    else {
        throw std::runtime_error{ "Unknown detected checksum" };
    }

    Logger::info("Running {} algorithm, total {} checksum block, {} need calculation, {} fixed.", algorithmUsed, result.computedBlocks, result.checksumBlocksThatAreChecked, result.fixNeeded);

    if (result.fixNeeded == 0) {
        Logger::info("The file already has its checksums correct, no change to the file was made.");
    }
    
    if (path) {
        writeFile(*path, _flash);
        Logger::info("File written at {}", path->string());
    }
        

    return 0;
}

EDC15FilePatch::ChecksumResult EDC15FilePatch::checksumTDI41()
{

    ChecksumResult finalResult{};
    finalResult.fixNeeded = false;

    std::vector<std::tuple<uint32_t, uint32_t, size_t, size_t>> checksums;

    checksums.emplace_back(0x00000000, 0x00000000, 0x00000, 0x08000);
    checksums.emplace_back(0x20575354, 0x35504531, 0x08000, 0x10000);
    checksums.emplace_back(0x00000000, 0xEFCD8631, 0x10000, 0x14000);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x14000, 0x4C000);

    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x4C000, 0x50000);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x50000, 0x50B80);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x50B80, 0x5C000);

    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x5C000, 0x60000);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x60000, 0x60B80);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x60B80, 0x6C000);
    
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x6C000, 0x70000);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x70000, 0x70B80);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x70B80, 0x7C000);

    for (const auto& i : checksums) {
        if (readWord(std::get<3>(i) - 4) == 0xC3C3) {
            continue;
        }
        auto res = checkAndFixChecksum(std::get<0>(i), std::get<2>(i), std::get<3>(i), std::get<1>(i));
        
        finalResult.computedBlocks++;
        finalResult.checksumBlocksThatAreChecked++;
        finalResult.fixNeeded += res.fixNeeded;
    }

    return finalResult;

}

EDC15FilePatch::ChecksumTYPE EDC15FilePatch::getChecksumType() {
    //seg010:000113E8       subc    r1, word_F8C0
    //seg010:000113EC       subc    r6, word_F8C2
    auto checksumTDI2000Addr = findPattern("32 F1 C0 F8 32 F6 C2 F8", 0, 0x4C000);


    Logger::debug("Pattern for TDI2000 checksum was {} {}", checksumTDI2000Addr ? "found" : "not found", checksumTDI2000Addr ? std::to_string(*checksumTDI2000Addr) : "");

    //seg010:00011472       calls   0, checksum_calculate
    //seg010:00011476       cmp     DPP2, #35h; '5'
    auto checksumTDI41V2Addr = findPattern("DA 00 84 15 46 02 35 00", 0, 0x4C000);
    Logger::debug("Pattern for TDI41V2 checksum was {} {}", checksumTDI41V2Addr ? "found" : "not found", checksumTDI41V2Addr ? std::to_string(*checksumTDI41V2Addr) : "");

    if (checksumTDI2000Addr && checksumTDI41V2Addr) {
        throw std::logic_error{ "Multiple checksum pattern detected, unable to determine checksum to use" };
    }
    else if (checksumTDI2000Addr) {
        return ChecksumTYPE::TDI2002;
    }
    else if (checksumTDI41V2Addr) {
        return ChecksumTYPE::TDI41V2;
    }
    else {
        return ChecksumTYPE::TDI41;
    }
}

EDC15FilePatch::ChecksumResult EDC15FilePatch::checksumTDI41V2()
{

    ChecksumResult finalResult{};
    finalResult.fixNeeded = false;

    std::vector<std::tuple<uint32_t, uint32_t, size_t, size_t>> checksums;

    checksums.emplace_back(0x00000000, 0x00000000, 0x00000, 0x08000);
    checksums.emplace_back(0x20575354, 0x35504531, 0x08000, 0x10000);
    checksums.emplace_back(0x00000000, 0xEFCD8631, 0x10000, 0x14000);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x14000, 0x58000);

    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x58000, 0x58B80);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x58B80, 0x64000);

    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x64000, 0x70000);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x70000, 0x70B80);
    checksums.emplace_back(0xEFCD8631, 0xEFCD8631, 0x70B80, 0x7C000);


    for (const auto& i : checksums) {
        if (readWord(std::get<3>(i) - 4) == 0xC3C3) {
            continue;
        }
        auto res = checkAndFixChecksum(std::get<0>(i), std::get<2>(i), std::get<3>(i), std::get<1>(i));

        finalResult.computedBlocks++;
        finalResult.checksumBlocksThatAreChecked++;
        finalResult.fixNeeded += res.fixNeeded;
    }

    return finalResult;

}

EDC15FilePatch::ChecksumResult EDC15FilePatch::checksumV2002()
{

    ChecksumResult result{};
    ChecksumResult tmpResult{};

    uint32_t b0 = checksum(0x00000000, 0x00000, 0x08000);
    b0 = MemoryOperations::pack(MemoryOperations::lo(b0) - 0x79CF, MemoryOperations::hi(b0) - 0x1033);
    result.computedBlocks++;

    uint32_t seedIn = MemoryOperations::pack(MemoryOperations::lo(b0) ^ 0xD565, MemoryOperations::hi(b0) + 0x308A);
    
    // First check
    tmpResult = checkAndFixChecksum(seedIn, 0x08000, 0x10000, 0x35504531);
    result.computedBlocks++;
    result.checksumBlocksThatAreChecked++;
    result.fixNeeded += tmpResult.fixNeeded;

    // r1=0x8631
    // r6=0xEFCD
    // acc = r6:r1
    uint32_t acc = 0xEFCD8631; // F8C4:F8C6                 

    // In the file, checksum is done 0x4000 by 0x4000 from 0x14000 to 0x4C000 included
    // But the last checksum is not used.
    // This is equivalent to the line below of directly checksumming from 0x14000 to 0x48000
    uint32_t mainChecksum = checksum(acc, 0x14000, 0x48000);
    result.computedBlocks++;


    // revert mainChecksum here and add some things
    {
        uint16_t pHigh = MemoryOperations::hi(mainChecksum) + 0x2E0B ;   // F8C0 += 0x2E0B
        uint16_t pLow = MemoryOperations::lo(mainChecksum) + 0x5219 ;   // F8C2 += 0x5219
        mainChecksum = MemoryOperations::pack(pHigh, pLow);
    }

    // 2nd checksum
    tmpResult = checkAndFixChecksum(mainChecksum, 0x70000, 0x70000 + 0x0B80, mainChecksum);
    result.computedBlocks++;
    result.checksumBlocksThatAreChecked++;
    uint32_t ncs = tmpResult.sum;
    result.fixNeeded += tmpResult.fixNeeded;

    //DPP0=0x34
    std::array<uint32_t, 3> baseDPPs = { 0x3C, 0x38, 0x34 };

    for (auto dpp : baseDPPs) {

        uint32_t baseAddr = dpp * 0x4000 - 0x80000;

        if (readWord(baseAddr) == 0xC3C3) continue;

        // 50000 -> 50B80, 60000 -> 60B80, 70000 -> 70B80
        tmpResult = checkAndFixChecksum(ncs, baseAddr, baseAddr + 0xB80, mainChecksum);
        result.computedBlocks++;
        result.checksumBlocksThatAreChecked++;
        uint32_t ncs2 = tmpResult.sum;
        result.fixNeeded += tmpResult.fixNeeded;;

        // 50B80 -> 5C000, 60B80 -> 6C000, 70B80 -> 7C000
        uint32_t seed = checksum(mainChecksum, baseAddr + 0xB80, baseAddr + 0xC000);
        result.computedBlocks++;

        // 4C000 -> 50000, 5C000 -> 60000, 6C000 -> 70000
        tmpResult = checkAndFixChecksum(seed, baseAddr - 0x4000, baseAddr, mainChecksum);
        result.computedBlocks++;
        result.checksumBlocksThatAreChecked++;
        result.fixNeeded += tmpResult.fixNeeded;

    }

    return result;

}

EDC15FilePatch::ChecksumResult EDC15FilePatch::checkAndFixChecksum(uint32_t seed, size_t start, size_t stop, uint32_t result) {

    ChecksumResult res;
    res.fixNeeded = false;

    uint32_t acc = checksum(seed, start, stop);
    if (acc != result) {
        res.fixNeeded = 1;
        auto corr = correction(seed, start, stop - 4, result);
        writeLittleEndian(stop - 4, static_cast<uint16_t>(corr >> 16));
        writeLittleEndian(stop - 2, static_cast<uint16_t>(corr));
    }
    res.sum = result;
    return res;
}

uint32_t EDC15FilePatch::checksum(uint32_t seed, size_t start, size_t stop)
{
    uint16_t r1, r6, r3, c;
    size_t cur_pos;

    cur_pos = start;

    r1 = seed & 0xFFFF;
    r6 = seed >> 16;
    while (1) {
        r3 = readWord(cur_pos); cur_pos += 2;
        r1 = r1 ^ r3;
        r1 = MemoryOperations::rolCarry(r1, r6, &c);
        r3 = readWord(cur_pos); cur_pos += 2;
        r6 = r6 - r3 - c;
        r6 = r6 ^ r1;
        if (cur_pos >= stop) {
            return (((uint32_t)r6) << 16) + r1;
        }
        r3 = readWord(cur_pos); cur_pos += 2;
        r1 = r1 - r3 - 1;
        r1 += 0xDAAD;
        r3 = readWord(cur_pos); cur_pos += 2;
        r6 = r6 ^ r3;
        r6 = MemoryOperations::ror(r6, r1);
        if (cur_pos >= stop) {
            return (((uint32_t)r6) << 16) + r1;
        }
    }

    return 0;
}

uint32_t EDC15FilePatch::correction(uint32_t seed, size_t start, size_t stop, uint32_t result)
{
    uint16_t seed_r1, seed_r6, res_r1, res_r6, c;
    uint32_t corr;

    seed = checksum(seed, start, stop);

    seed_r1 = seed & 0xFFFF;
    seed_r6 = seed >> 16;

    res_r1 = result & 0xFFFF;
    res_r6 = result >> 16;

    res_r6 = MemoryOperations::rolCarry(res_r6, res_r1, &c);
    corr = res_r6 ^ seed_r6;
    res_r1 = res_r1 - 0xDAAD;
    corr += (seed_r1 - res_r1 - 1) << 16;

    return corr;
}


void EDC15FilePatch::writeVagMessagesToFile(const std::filesystem::path& path)
{
    std::ofstream file{ path, std::ios::out | std::ios::trunc };
    if (!file) {
        throw std::runtime_error{ std::format("Cannot open {}", path.string()) };
    }

    auto VAGMessagesToRamAddr = getMessageToRamAddrFromMap();

    for (const auto& [message, addr] : VAGMessagesToRamAddr) {
        file << std::format("{:04X} {:04X}\n", message, addr);
    }

}
