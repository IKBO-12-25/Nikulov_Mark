CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2

APP := build/variant17
SOURCE := src/main.cpp
INPUT ?= examples/web_server.conf
OUTPUT ?= result.xml

.PHONY: all test run clean

all: $(APP)

$(APP): $(SOURCE)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SOURCE) -o $(APP)

test:
	./tests/run_tests.sh

run: $(APP)
	./$(APP) -o $(OUTPUT) < $(INPUT)

clean:
	rm -rf build $(OUTPUT)
