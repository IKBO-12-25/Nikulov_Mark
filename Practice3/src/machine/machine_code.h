#pragma once

#include "instruction.h"

#include <string>
#include <vector>

MachineCode translateInstruction(const Instruction& instruction);
std::vector<MachineCode> translateProgram(const std::vector<Instruction>& program);

void writeBinary(
    const std::string& path,
    const std::vector<MachineCode>& machineCode
);

void printMachineCode(const std::vector<MachineCode>& machineCode);