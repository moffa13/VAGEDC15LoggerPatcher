#include "EDC15FilePatch.h"
#include "H86Interpreter.h"

#include <array>


void EDC15FilePatch::findKWP2000TimingsP() {
    /*auto movE404 = findPatterns("46 XX 2E 00 ED XX", 0);
    int t = 0xFF;*/
}

/// <summary>
/// Finds the KWP2000 handler address
/// Finds the default jump address and the last jump from compare instruction as well
/// because the new jump will overwrite them.
/// </summary>
/// <param name="finalFile"></param>
/// <param name="handlerBin"></param>
EDC15FilePatch::HookSite EDC15FilePatch::findHookSite() const {

    // cmpb    rl4, #81h --> 47 F8 81 00
    // jmpr    cc_Z, XX --> 2D XX
    // cmpb    rl4, #1h --> 49 81
    auto patterns = findPatterns("47 F8 81 00 2D XX 49 81", 0);
    if (patterns.size() == 0) {
        throw std::runtime_error{"Pattern for hook was not found"};
    }
    else if (patterns.size() > 1) {
        throw std::runtime_error{ "More than one pattern for hook was found, cannot proceed" };
    }

    size_t SID81HandlerPos = patterns[0];

    // CALLS ... JMPR ...
    auto firstCallsPattern = findPattern("DA XX XX XX 0D XX", SID81HandlerPos);

    if (!firstCallsPattern)
        throw std::runtime_error{ "Cannot find calls instr which defines the end of the handler switch" };

    size_t callsPos = *firstCallsPattern;

    // CMPB rl4 ...
    auto lastCmpPattern = findPattern("47 F8", callsPos, SID81HandlerPos, SearchDirection::Backward);

    if (!lastCmpPattern)
        throw std::runtime_error{ "Cannot find last cmpb, this error is unlikely to happen" };

    size_t lastCmpPos = *lastCmpPattern;

    size_t lastRelativeJMPAddr = lastCmpPos + 4; // Last Cmp is 4 bytes
    size_t caseDefaultRelativeJMPAddr = lastRelativeJMPAddr + 2; // Last jmp is 2 bytes

    HookSite hookSite;
    hookSite.hookPosition = lastCmpPos;
    hookSite.nextHandlerAddr = relativeJumpToAddr(callsPos + 4);
    hookSite.overWrittenCmpJmpAddr = relativeJumpToAddr(lastRelativeJMPAddr);
    hookSite.defaultTargetAddr = relativeJumpToAddr(caseDefaultRelativeJMPAddr);

    return hookSite;
}

/// <summary>
/// Finds out the real address a relative jump is pointing to
/// </summary>
/// <param name="jumpAddr"></param>
/// <returns></returns>
size_t EDC15FilePatch::relativeJumpToAddr(size_t jumpAddr) const {
    int8_t JMPvalue = _flash[jumpAddr + 1]; // next instr and the value so +1
    return jumpAddr + 2 * JMPvalue + 2;
}

/// <summary>
/// Builds the set of bytes that define a C166 jmps instruction based on an address
/// It generates the segment and adds the offset
/// </summary>
/// <param name="ecuAddress"></param>
/// <returns></returns>
std::array<uint8_t, 4> EDC15FilePatch::buildJmps(size_t ecuAddress)
{
    std::array<uint8_t, 4> instruction{};
    // The 4 msbits represent the segment
    uint8_t segment = static_cast<uint8_t>(ecuAddress >> 16);

    instruction[0] = 0xFA; // jmps
    instruction[1] = segment; // segment in ecu
    instruction[2] = static_cast<uint8_t>(ecuAddress);
    instruction[3] = static_cast<uint8_t>(ecuAddress >> 8);

    return instruction;
}

void EDC15FilePatch::writeAt(size_t offset, std::span<const uint8_t> bytes) {
    if (offset + bytes.size() > _flash.size())
        throw std::runtime_error{ "The patch address is outside of the EDC15 flash bounds" };
    std::copy(bytes.begin(), bytes.end(), _flash.begin() + offset);
}

void EDC15FilePatch::patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin, size_t patchAddress)
{
    auto site = findHookSite();

    H86Interpreter h86Interpreter{ handlerBin };
    std::vector<WrittenRange> wr = h86Interpreter.apply(_flash, H86Interpreter::OffsetType::OFFSET_NEGATIVE, EDC15File::flashToECUOffset, 0xC3);

    // TODO: find and replace in handler code
    // Overwritten jump addr
    // Overwritten default case addr
    // Branch the code following the handler processing
    // Locate the struct containing all ecu specific data by using magic REPLACE_BLOCK_MAGIC in patch_preprocessor.h
    // Locate all the needed ram values by jumping into handler code
    // Be sure to use wr to check we only write in code applied by our interpreter

    // Write the main jump to our handler
    writeAt(site.hookPosition, buildJmps(patchAddress));

    // Add some padding to be clean
    std::array < uint8_t, 4 > padding{ 0xCC, 0x00, 0xCC, 0x00 };
    writeAt(site.hookPosition + 4, padding);

    writeFile(finalFile, _flash);
}