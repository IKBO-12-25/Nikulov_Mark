#include "machine_code.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

MachineCode translateInstruction(const Instruction& instruction) {
    MachineCode result{};

    result[0] = instruction.opcode;

    for (std::size_t i = 0; i < 4; ++i) {
        result[i + 1] = static_cast<std::uint8_t>(
            (instruction.operand >> (i * 8)) & 0xFF
        );
    }

    return result;
}

std::vector<MachineCode> translateProgram(
    const std::vector<Instruction>& program
) {
    std::vector<MachineCode> result;

    for (const auto& instruction : program) {
        result.push_back(translateInstruction(instruction));
    }

    return result;
}

void writeBinary(
    const std::string& path,
    const std::vector<MachineCode>& machineCode
) {
    std::ofstream file(path, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Cannot open output file: " + path);
    }

    for (const auto& instruction : machineCode) {
        file.write(
            reinterpret_cast<const char*>(instruction.data()),
            static_cast<std::streamsize>(instruction.size())
        );
    }
}

void printMachineCode(const std::vector<MachineCode>& machineCode) {
    for (const auto& instruction : machineCode) {
        for (const auto byte : instruction) {
            std::cout << std::hex;
            std::cout.width(2);
            std::cout.fill('0');
            std::cout << static_cast<int>(byte) << ' ';
        }

        std::cout << '\n';
    }

    std::cout << std::dec;
}