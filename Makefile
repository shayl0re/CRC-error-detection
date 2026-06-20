CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

SRC      = src/crc.cpp
TARGET   = crc
TEST_SRC = tests/test_crc.cpp
TEST_BIN = tests/run_tests

.PHONY: all build test clean run

all: build test

build:
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)
	@echo "✔  Built: ./$(TARGET)"

test:
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $(TEST_BIN)
	./$(TEST_BIN)

run: build
	./$(TARGET)

stats: build
	@echo "Running stats mode demo..."
	./$(TARGET) --stats 10110101 100000111

clean:
	rm -f $(TARGET) $(TEST_BIN)

help:
	@echo ""
	@echo "  make build   — compile the main program"
	@echo "  make test    — compile and run unit tests"
	@echo "  make run     — build and launch interactive mode"
	@echo "  make stats   — demo statistics mode"
	@echo "  make clean   — remove binaries"
	@echo ""
