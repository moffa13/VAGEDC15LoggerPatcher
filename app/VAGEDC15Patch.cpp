#include "Core/CommandInterpreter.h"
#include "EDC15/EDC15FilePatch.h"
#include "EDC15/EDC15Checksum.h"
#include "Logging/Logger.h"
#include <string_view>
#include <format>

#define ECU_SPECIFIC_CONFIG_FILENAME "ecu_message_ram_mapping.txt"


void printUsage(std::string_view errorMessage = "");

/// <summary>
/// 
/// </summary>
/// <param name="argc"></param>
/// <param name="argv"></param>
/// <returns>
/// 0 means success
/// 1 means command-line error
/// 2 means that the program failed
/// </returns>
int main(int argc, char* argv[])
{

    Logger::print("------------------ VAGEDC15Logger flash tool ------------------");
    Logger::print("                 Created By Moffa13@moffa13.com                ");
    Logger::breakLine(1);

#ifdef NDEBUG
    Logger::level = Logger::Level::Info;
#else
    Logger::level = Logger::Level::Debug;
#endif



    CommandInterpreter interpreter{ argc, argv };

    if (interpreter.getCommand().has_value()) {

        if (interpreter.isCommand("patch")) {

            interpreter.addNeedsValue("rom");
            interpreter.addNeedsValue("handler");
            interpreter.addNeedsValue("handler-address");
            interpreter.addNeedsValue("vin");

            size_t patchAddress{ 0 };

            auto romOpt = interpreter.getOption("rom");
            auto handlerOpt = interpreter.getOption("handler");
            auto vinOpt = interpreter.getOption("vin");


            try {
                auto addrOpt = interpreter.getOptionHex("handler-address");
                if (!addrOpt) {
                    printUsage("patch-address option is required and should have a value in hex format (e.g 0x8C420 or 8C420)");
                    return 1;
                }
                patchAddress = *addrOpt;
            }
            catch (const std::runtime_error& e) {
                Logger::error("{}", e.what());
                return 1;
            }

            bool shouldDryRun = interpreter.hasOption("--dry-run");
            bool shouldChecksum = !interpreter.hasOption("no-checksum");
            bool shouldEncrypt = !interpreter.hasOption("no-encrypt");

            if (!romOpt) {
                printUsage("rom option is required and a valid file should be provided");
                return 1;
            }

            if (!handlerOpt) {
                printUsage("handler option is required and a valid file should be provided");
                return 1;
            }

            if (!vinOpt && shouldEncrypt) {
                printUsage("VIN option is required and a valid one should be provided (17 digits)");
                return 1;
            }


            try {
                std::filesystem::path binaryFile{ *romOpt };

                if (!shouldEncrypt) {
                    Logger::info("Encryption of patch is DISABLED");
                }

                if (!shouldChecksum) {
                    Logger::info("Final checksum is DISABLED");
                }

                EDC15File edc15File{ binaryFile };
                EDC15FilePatch edc15Patch{ edc15File };
                
                edc15Patch.patchKWP2000CustomHandler(*handlerOpt, patchAddress, vinOpt, shouldEncrypt, shouldDryRun);

                if (shouldChecksum) {
                    EDC15Checksum cs{ edc15File };
                    cs.checksum();
                }
                

                auto newRomFilepath = std::filesystem::current_path() / binaryFile.filename().replace_extension(".patched.bin");

                edc15File.writeFile(newRomFilepath);

		        Logger::info("Successfully created the patched file at {}", newRomFilepath.string());
                return 0;
            }
            catch (std::exception& e) {
                Logger::error("An Error occured: {}", e.what());
                return 2;
            }

            
        }
        else if (interpreter.isCommand("rom-infos")) {
            interpreter.addNeedsValue("rom");
            auto romOpt = interpreter.getOption("rom");
            if (!romOpt) {
                printUsage("rom option is required and a valid file should be provided");
                return 1;
            }
            try {
                std::filesystem::path binaryFile{ *romOpt };
                EDC15File edc15File{ binaryFile };
                EDC15FilePatch edc15Patch{ edc15File };
                Logger::info(edc15Patch.romInfos());
                return 0;
            }
            catch (std::exception& e) {
                Logger::error("An Error occured: {}", e.what());
                return 2;
            }
        }
        else if (interpreter.isCommand("write-ecu-config")) {

            // Usage VAGEDC15Logger.exe write-ecu-config <binary_file>

            if (interpreter.countFreeArgs() != 1) {
                printUsage("write-ecu-config takes exactly one argument: a binary file");
                return 1;
            }

            std::string outputFile = std::format("./{}", ECU_SPECIFIC_CONFIG_FILENAME);

            EDC15File edc15File{ interpreter.freeArg(0) };

            EDC15FilePatch edc15Patch{ edc15File };

            edc15Patch.writeVagMessagesToFile(outputFile);

            Logger::info("Config file successfully written next to VAGEDC15Logger.exe");
            Logger::info("Please keep it there as it will be used for logging");

            return 0;
        }
        else if (interpreter.isCommand("checksum")) {

            interpreter.addNeedsValue("out");
            auto romOpt = interpreter.getOption("out");

            if (interpreter.countFreeArgs() != 1) {
                printUsage("checksum takes exactly one free argument: a binary file");
                return 1;
            }
            

            std::string outputFile = std::format("./{}", ECU_SPECIFIC_CONFIG_FILENAME);

            EDC15File edc15File{ interpreter.freeArg(0) };

            EDC15Checksum edc15Checksum{ edc15File };

            edc15Checksum.checksum(romOpt);


            return 0;
        }
        else {
            printUsage();
            return 1;
        }
    }
    else {
        printUsage();
        return 1;
    }
}
    

void printUsage(std::string_view errorMessage) {

    if (!errorMessage.empty()) {
        Logger::error(errorMessage);
        Logger::breakLine(1);
    }
    Logger::print("Usage: VAGEDC15Patch.exe <command> [options]");
    Logger::breakLine(1);
    Logger::print("Commands:");
    Logger::print("  patch --rom <file> --handler <H86_file> --handler-address <hex-address> [--dry-run] [--no-checksum]    Patch a binary file");
    Logger::print("  rom-infos --rom <file>     Get infos of a binary file (hook location, variables addresses, ...)");
    Logger::print("  checksum <binary-file> [--out <file>]   Calculate the checksum of the EDC15 File and write it with the <out> option");
    Logger::print("  write-ecu-config <binary-file>     Write ecu-specific config");

    Logger::breakLine(1);
    Logger::print("Examples:");
    Logger::print("  VAGEDC15Patch.exe patch --rom 038906019NJ.bin --handler ddli.h86 --handler-address 0x8C420");
    Logger::print("  VAGEDC15Patch.exe rom-infos --rom 038906019NJ.bin");
    Logger::print("  VAGEDC15Patch.exe checksum 038906019NJ.bin --out 038906019NJ.cs.bin");
    Logger::print("  VAGEDC15Patch.exe write-ecu-config 038906019NJ.bin");
}
