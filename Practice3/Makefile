CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic
BUILD_DIR = build

SOURCE_FILES = $(wildcard src/*.cpp)
TEST_FILES = $(wildcard tests/*.cpp)

TARGET = $(BUILD_DIR)/uvm
TEST_TARGET = $(BUILD_DIR)/tests

.PHONY: all clean test run

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(SOURCE_FILES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SOURCE_FILES) -o $(TARGET)

$(TEST_TARGET): $(TEST_FILES) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(TEST_FILES) -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
