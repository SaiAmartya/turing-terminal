CXX ?= c++
CXXFLAGS ?= -std=c++17 -O3 -Wall -Wextra -Wpedantic
LDFLAGS ?=

BIN_DIR := build
BIN     := $(BIN_DIR)/turing-terminal
TEST_BIN := $(BIN_DIR)/test_simulation

SRC      := src/main.cpp
HDRS     := src/grid.hpp src/presets.hpp src/colormap.hpp src/renderer.hpp
TEST_SRC := tests/test_simulation.cpp

.PHONY: all clean test smoke install

all: $(BIN)

$(BIN): $(SRC) $(HDRS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $(SRC) -o $@ $(LDFLAGS)

$(TEST_BIN): $(TEST_SRC) $(HDRS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -Isrc $(TEST_SRC) -o $@ $(LDFLAGS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

test: $(TEST_BIN)
	$(TEST_BIN)

smoke: $(BIN)
	bash tests/smoke_test.sh

install: $(BIN)
	install -d $(DESTDIR)/usr/local/bin
	install -m 0755 $(BIN) $(DESTDIR)/usr/local/bin/turing-terminal

clean:
	rm -rf $(BIN_DIR)
