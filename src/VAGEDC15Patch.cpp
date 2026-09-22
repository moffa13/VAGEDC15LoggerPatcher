#include "Logging/Logger.h"
#include "Core/CommandInterpreter.h"
#include "VIN.h"

#include <string_view>



void printUsage(std::string_view errorMessage = "");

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

        if (interpreter.isCommand("flash")) {

            interpreter.addNeedsValue("file");

            if (interpreter.hasOption("file") && interpreter.optionHasValue("file")) {
                fnv1a(nullptr, 0, 0);
            }
            else {
                printUsage("file option is required and a valid file should be provided");
                return 1;
            }

            return 0;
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
    Logger::print("  flash --file <file>                 Flash a binary file");

    Logger::breakLine(1);
    Logger::print("Examples:");
    Logger::print("  VAGEDC15Logger.exe flash --file 038906019NJ.bin");
}