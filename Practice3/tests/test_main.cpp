
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main() {
    const std::string inputPath = "build/test_input.json";
    const std::string binaryPath = "build/test_output.bin";

    {
        std::ofstream input(inputPath);

        if (!input) {
            std::cerr << "Cannot create test input\n";
            return 1;
        }

        input << R"([
            {"command": "LOAD_CONST", "value": 557},
            {"command": "READ", "offset": 302},
            {"command": "WRITE", "address": 127},
            {"command": "LESS", "address": 555}
        ])";
    }

    const std::string command =
        "./build/uvm " + inputPath + " " + binaryPath;

    if (std::system(command.c_str()) != 0) {
        std::cerr << "Assembler execution failed\n";
        return 1;
    }

    std::ifstream binary(binaryPath, std::ios::binary);

    if (!binary) {
        std::cerr << "Cannot open binary output\n";
        return 1;
    }

    const std::vector<std::uint8_t> actual(
        std::istreambuf_iterator<char>(binary),
        {}
    );

    const std::vector<std::uint8_t> expected = {
        0x88, 0x2D, 0x02, 0x00, 0x00,
        0xCB, 0x2E, 0x01, 0x00, 0x00,
        0xB6, 0x7F, 0x00, 0x00, 0x00,
        0x3B, 0x2B, 0x02, 0x00, 0x00
    };

    if (actual != expected) {
        std::cerr << "Machine code test failed\n";
        return 1;
    }

    std::cout << "All machine code tests passed!\n";
    return 0;
}
