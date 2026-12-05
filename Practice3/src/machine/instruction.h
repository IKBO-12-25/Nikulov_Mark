#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct Instruction {
    std::string command;
    std::uint8_t opcode;
    std::uint32_t operand;
};

using MachineCode = std::array<std::uint8_t, 5>;