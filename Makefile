BUILD := build
CXX := clang++
CXXFLAGS := -std=c++17 -Wall -Werror -Iinclude

.PHONY: all clean test

all: $(BUILD)/stcps tests/stcps_tests

$(BUILD)/stcps: src/main.cpp src/server.cpp include/server.h | $(BUILD)
	$(CXX) $(CXXFLAGS)  src/main.cpp src/server.cpp -o $@

$(BUILD):
	mkdir -p $(BUILD)

tests/stcps_tests: tests/stcps_tests.cpp src/server.cpp include/server.h
	$(CXX) $(CXXFLAGS) tests/stcps_tests.cpp src/server.cpp -o $@
	chmod +x $@

test:
	./tests/stcps_tests

clean:
	rm -rf $(BUILD) tests/stcps_tests
