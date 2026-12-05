
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic

BUILD_DIR = build
SOURCE_DIR = src
TEST_DIR = tests

SOURCES = $(wildcard $(SOURCE_DIR)/*.cpp)

.PHONY: all test clean run

all: $(BUILD_DIR)/uvm

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/uvm: $(SOURCES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

$(BUILD_DIR)/tests: $(TEST_DIR)/test_main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

test: $(BUILD_DIR)/uvm $(BUILD_DIR)/tests
	./$(BUILD_DIR)/tests

run: $(BUILD_DIR)/uvm
	./$(BUILD_DIR)/uvm examples/specification.json output.bin --test

clean:
	rm -rf $(BUILD_DIR)
