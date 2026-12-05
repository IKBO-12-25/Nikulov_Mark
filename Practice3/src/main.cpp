
#include <cstdint>
#include <fstream>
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

void printIntermediateRepresentation(
    const std::vector<Instruction>& instructions
) {
    for (std::size_t i = 0; i < instructions.size(); ++i) {
        const auto& instruction = instructions[i];

        std::cout << "Instruction " << i << ":\n";
        std::cout << "  command: " << instruction.command << '\n';
        std::cout << "  A: " << static_cast<int>(instruction.opcode)
                  << '\n';
        std::cout << "  B: " << instruction.operand << "\n\n";
    }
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

    (void)outputPath;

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

        if (testMode) {
            printIntermediateRepresentation(instructions);
        } else {
            std::cout << "Assembled commands: "
                      << instructions.size() << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "Assembler error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
