#include "assembler/assembler.h"
#include "interpreter/interpreter.h"
#include "machine/machine_code.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
std::uint32_t parseAddress(const std::string& value) {
    std::size_t position = 0;
    const auto address = std::stoul(value, &position);

    if (position != value.size() || address > 65535) {
        throw std::runtime_error("Invalid address: " + value);
    }

    return static_cast<std::uint32_t>(address);
}

void runAssembler(int argc, char* argv[]) {
    const std::string inputPath = argv[1];
    const std::string outputPath = argv[2];

    const auto program = loadAndAssemble(inputPath);
    const auto machineCode = translateProgram(program);

    writeBinary(outputPath, machineCode);

    std::cout << "Instructions: " << machineCode.size() << '\n';

    if (argc == 4 && std::string(argv[3]) == "--test") {
        printMachineCode(machineCode);
    }
}

void runInterpreter(char* argv[]) {
    const std::string binaryPath = argv[1];
    const std::string dumpPath = argv[2];

    const auto startAddress = parseAddress(argv[3]);
    const auto endAddress = parseAddress(argv[4]);

    interpret(binaryPath, dumpPath, startAddress, endAddress);

    std::cout << "Memory dump saved to " << dumpPath << '\n';
}
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 3 || (argc == 4 && std::string(argv[3]) == "--test")) {
            runAssembler(argc, argv);
            return 0;
        }

        if (argc == 5) {
            runInterpreter(argv);
            return 0;
        }

        std::cerr
            << "Assembler:   ./uvm input.json output.bin [--test]\n"
            << "Interpreter: ./uvm input.bin dump.csv start end\n";

        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}