
#include <array>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

struct Instruction {
    std::string command;
    std::uint8_t opcode;
    std::uint32_t operand;
};

using MachineCode = std::array<std::uint8_t, 5>;

std::uint32_t getMaxOperand(const std::string& command) {
    if (command == "LOAD_CONST") {
        return (1U << 31U) - 1U;
    }

    if (command == "READ") {
        return (1U << 14U) - 1U;
    }

    if (command == "WRITE" || command == "LESS") {
        return (1U << 25U) - 1U;
    }

    throw std::runtime_error("Unknown command: " + command);
}

std::uint8_t getOpcode(const std::string& command) {
    if (command == "LOAD_CONST") {
        return 136;
    }

    if (command == "READ") {
        return 203;
    }

    if (command == "WRITE") {
        return 182;
    }

    if (command == "LESS") {
        return 59;
    }

    throw std::runtime_error("Unknown command: " + command);
}

std::string getOperandName(const std::string& command) {
    if (command == "LOAD_CONST") {
        return "value";
    }

    if (command == "READ") {
        return "offset";
    }

    return "address";
}

Instruction parseInstruction(const std::string& object) {
    const std::regex commandPattern(
        R"REGEX("command"\s*:\s*"([A-Z_]+)")REGEX"
    );

    std::smatch commandMatch;

    if (!std::regex_search(object, commandMatch, commandPattern)) {
        throw std::runtime_error("Missing command field");
    }

    const std::string command = commandMatch[1].str();
    const std::string operandName = getOperandName(command);

    const std::regex operandPattern(
        "\"" + operandName + R"("\s*:\s*([0-9]+))"
    );

    std::smatch operandMatch;

    if (!std::regex_search(object, operandMatch, operandPattern)) {
        throw std::runtime_error(
            "Missing operand field: " + operandName
        );
    }

    std::uint32_t operand = 0;

    try {
        const unsigned long long value =
            std::stoull(operandMatch[1].str());

        if (value > std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error("Operand is too large");
        }

        operand = static_cast<std::uint32_t>(value);
    } catch (const std::invalid_argument&) {
        throw std::runtime_error("Invalid operand");
    } catch (const std::out_of_range&) {
        throw std::runtime_error("Operand is out of range");
    }

    if (operand > getMaxOperand(command)) {
        throw std::runtime_error("Operand exceeds field size");
    }

    return {command, getOpcode(command), operand};
}

std::vector<Instruction> assemble(const std::string& source) {
    const std::regex objectPattern(R"(\{[^{}]*\})");
    std::vector<Instruction> instructions;

    for (auto it = std::sregex_iterator(
             source.begin(), source.end(), objectPattern);
         it != std::sregex_iterator(); ++it) {
        instructions.push_back(parseInstruction(it->str()));
    }

    if (instructions.empty()) {
        throw std::runtime_error("No instructions found");
    }

    return instructions;
}

MachineCode translateInstruction(const Instruction& instruction) {
    MachineCode bytes{};

    bytes[0] = instruction.opcode;

    for (std::size_t i = 0; i < 4; ++i) {
        bytes[i + 1] = static_cast<std::uint8_t>(
            (instruction.operand >> (i * 8U)) & 0xFFU
        );
    }

    return bytes;
}

std::vector<MachineCode> translateProgram(
    const std::vector<Instruction>& instructions
) {
    std::vector<MachineCode> machineCode;

    for (const auto& instruction : instructions) {
        machineCode.push_back(translateInstruction(instruction));
    }

    return machineCode;
}

void writeBinary(
    const std::string& path,
    const std::vector<MachineCode>& machineCode
) {
    std::ofstream output(path, std::ios::binary);

    if (!output) {
        throw std::runtime_error("Cannot open output file: " + path);
    }

    for (const auto& instruction : machineCode) {
        output.write(
            reinterpret_cast<const char*>(instruction.data()),
            static_cast<std::streamsize>(instruction.size())
        );
    }

    if (!output) {
        throw std::runtime_error("Failed to write binary file");
    }
}

void printMachineCode(const std::vector<MachineCode>& machineCode) {
    for (const auto& instruction : machineCode) {
        for (std::size_t i = 0; i < instruction.size(); ++i) {
            if (i != 0) {
                std::cout << ' ';
            }

            std::cout << "0x"
                      << std::uppercase
                      << std::hex
                      << std::setw(2)
                      << std::setfill('0')
                      << static_cast<int>(instruction[i]);
        }

        std::cout << '\n';
    }

    std::cout << std::dec;
}

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 4) {
        std::cerr
            << "Usage: uvm <input.json> <output.bin> [--test]\n";
        return 1;
    }

    const std::string inputPath = argv[1];
    const std::string outputPath = argv[2];
    const bool testMode = argc == 4 &&
                          std::string(argv[3]) == "--test";

    if (argc == 4 && !testMode) {
        std::cerr << "Unknown option\n";
        return 1;
    }

    try {
        std::ifstream input(inputPath);

        if (!input) {
            throw std::runtime_error("Cannot open input file");
        }

        const std::string source(
            (std::istreambuf_iterator<char>(input)),
            std::istreambuf_iterator<char>()
        );

        const auto instructions = assemble(source);
        const auto machineCode = translateProgram(instructions);

        writeBinary(outputPath, machineCode);

        std::cout << "Assembled commands: "
                  << machineCode.size() << '\n';

        if (testMode) {
            printMachineCode(machineCode);
        }
    } catch (const std::exception& error) {
        std::cerr << "Assembler error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
