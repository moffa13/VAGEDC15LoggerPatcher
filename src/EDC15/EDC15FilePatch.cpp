#include "EDC15FilePatch.h"

void EDC15FilePatch::findKWP2000TimingsP() {
    /*auto movE404 = findPatterns("46 XX 2E 00 ED XX", 0);
    int t = 0xFF;*/
}

void EDC15FilePatch::patchFileSegmentJump(const std::filesystem::path& path, std::vector<uint8_t> patch, size_t patchAddress, std::vector<uint8_t> padding, size_t callingAddress) {
    if (patchAddress + patch.size() > _flash.size()) {
        throw std::runtime_error{ "The patch overflows the file" };
    }

    if (!isEmptyBlock(patchAddress, patch.size(), 0xC3)) {
        throw std::runtime_error{ "The place to insert patch is not empty in the original file" };
    }

    // Copy the patch
    std::copy(patch.begin(), patch.end(), _flash.begin() + patchAddress);


    // The 4 msbits represent the segment
    // Flash is loaded at 0x80000 in ECU so +8
    uint8_t segment = static_cast<uint8_t>(patchAddress >> 16) + 8;

    std::vector<uint8_t> instruction{};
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

void EDC15FilePatch::patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin) {

    // nop nop
    std::vector<uint8_t> padding{ 0xCC, 0x00, 0xCC, 0x00 };

    size_t patchAddress{ 0xC420 };
    size_t callingAddress{ 0x346CA };

    auto patch = readFile(handlerBin);

    // The patch starts a patchAddress in the handlerBin file
    patch.assign(patch.begin() + patchAddress, patch.end());

    patchFileSegmentJump(finalFile, patch, patchAddress, padding, callingAddress);
}

void EDC15FilePatch::writeCustomLoggerToFile()
{

    // Yet to be implemented

}