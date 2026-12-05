
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

bool containsAll(
    const std::string& output,
    const std::vector<std::string>& expected
) {
    for (const auto& value : expected) {
        if (output.find(value) == std::string::npos) {
            return false;
        }
    }

    return true;
}

int main() {
    const std::string inputPath = "build/test_input.json";
    const std::string outputPath = "build/test_output.txt";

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
        "./build/uvm " + inputPath +
        " build/unused.bin --test > " + outputPath;

    if (std::system(command.c_str()) != 0) {
        std::cerr << "Assembler execution failed\n";
        return 1;
    }

    std::ifstream outputFile(outputPath);

    if (!outputFile) {
        std::cerr << "Cannot read assembler output\n";
        return 1;
    }

    const std::string output(
        (std::istreambuf_iterator<char>(outputFile)),
        std::istreambuf_iterator<char>()
    );

    const std::vector<std::string> expected = {
        "command: LOAD_CONST",
        "A: 136",
        "B: 557",
        "command: READ",
        "A: 203",
        "B: 302",
        "command: WRITE",
        "A: 182",
        "B: 127",
        "command: LESS",
        "A: 59",
        "B: 555"
    };

    if (!containsAll(output, expected)) {
        std::cerr << "IR test failed\n";
        std::cerr << output;
        return 1;
    }

    std::cout << "All assembler tests passed!\n";
    return 0;
}
