#include "EDC15FilePatch.h"
#include "H86Interpreter.h"

void EDC15FilePatch::findKWP2000TimingsP() {
    /*auto movE404 = findPatterns("46 XX 2E 00 ED XX", 0);
    int t = 0xFF;*/
}

/// <summary>
/// Adds a patch to the flash and sets a jump to that patch at the specified address.
/// Also adds the specified padding after replacing code at <paramref name="callingAddress" /> if necessary
/// </summary>
/// <param name="path"></param>
/// <param name="patch"></param>
/// <param name="patchAddress"></param>
/// <param name="padding"></param>
/// <param name="callingAddress"></param>
void EDC15FilePatch::patchFileSegmentJump(const std::filesystem::path& path, const std::filesystem::path& patch, size_t patchAddress, std::vector<uint8_t> padding, size_t callingAddress) {


    H86Interpreter h86Interpreter{ patch };
    h86Interpreter.apply(_flash, H86Interpreter::OffsetType::OFFSET_NEGATIVE, EDC15File::flashToECUOffset, 0xC3);

    // The 4 msbits represent the segment
    // Flash is loaded at 0x80000 in ECU so +8
    uint8_t segment = static_cast<uint8_t>(patchAddress >> 16);

    std::vector<uint8_t> instruction{};
    instruction.reserve(4);
    instruction.push_back(0xFA); // jmps
    instruction.push_back(segment); // segment in ecu
    instruction.push_back(static_cast<uint8_t>(patchAddress));
    instruction.push_back(static_cast<uint8_t>(patchAddress >> 8));


    // Copy the jump instruction
    std::copy(instruction.begin(), instruction.end(), _flash.begin() + callingAddress);

    // Copy the padding after instruction
    std::copy(padding.begin(), padding.end(), _flash.begin() + callingAddress + instruction.size());


    writeFile(path, _flash);
}

/// <summary>
/// Finds the KWP2000 handler address
/// </summary>
/// <param name="finalFile"></param>
/// <param name="handlerBin"></param>
void EDC15FilePatch::findKWP2000Handler(const std::filesystem::path& finalFile, const std::filesystem::path& patchBin, size_t patchAddress) {

    if (patchAddress + 4 - EDC15File::flashToECUOffset > _flash.size())
        throw std::runtime_error{"The patch address is outside of the EDC15 flash bounds"};

    // nop nop
    std::vector<uint8_t> padding{ 0xCC, 0x00, 0xCC, 0x00 };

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

    size_t lastRelativeJMPAddr = lastCmpPos + 4;
    int8_t lastRelativeJMPvalue = _flash[lastRelativeJMPAddr + 1]; // next instr and the value so +1
    size_t caseDefaultRelativeJMPAddr = lastRelativeJMPAddr + 2;
    int8_t caseDefaultRelativeJMPValue = _flash[caseDefaultRelativeJMPAddr + 1];

    size_t lastRelativeJMPPointingAddr = lastRelativeJMPAddr + 2 * lastRelativeJMPvalue + 2;
    size_t caseDefaultRelativeJMPPointingAddr = caseDefaultRelativeJMPAddr + 2 * caseDefaultRelativeJMPValue + 2;

    patchFileSegmentJump(finalFile, patchBin, patchAddress, padding, lastCmpPos);
}