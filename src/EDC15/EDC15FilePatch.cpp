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
void EDC15FilePatch::patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& patchBin, size_t patchAddress) {

    // nop nop
    std::vector<uint8_t> padding{ 0xCC, 0x00, 0xCC, 0x00 };
    size_t callingAddress{ 0x346CA };
    patchFileSegmentJump(finalFile, patchBin, patchAddress, padding, callingAddress);
}

void EDC15FilePatch::writeCustomLoggerToFile()
{

    // Yet to be implemented

}