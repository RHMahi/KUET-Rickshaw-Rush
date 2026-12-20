# KUET Rickshaw Rush - build file
#
# Works from the MSYS2 UCRT64 shell on Windows (any install location) and on
# Linux/macOS with SFML 3 and libsodium installed. Library flags come from
# pkg-config; if pkg-config is unavailable, plain -l flags are used.
#
#   make          build the game (game.exe on Windows, ./game elsewhere)
#   make run      build and run the game from the repository root
#   make test     build and run the unit tests
#   make dist     copy the game, its DLLs (Windows) and assets/ into dist/
#   make clean    remove build output

CXX      ?= g++
CXXFLAGS ?= -O2
CXXFLAGS += -std=c++17 -Wall -Wextra -Iinclude
CPPFLAGS += -MMD -MP

PKG_CONFIG ?= pkg-config
PKGS := sfml-graphics sfml-window sfml-system sfml-audio libsodium

PKG_CFLAGS := $(shell $(PKG_CONFIG) --cflags $(PKGS) 2>/dev/null)
PKG_LIBS   := $(shell $(PKG_CONFIG) --libs $(PKGS) 2>/dev/null)
ifeq ($(strip $(PKG_LIBS)),)
PKG_LIBS := -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -lsodium
endif
CXXFLAGS += $(PKG_CFLAGS)
LDLIBS   += $(PKG_LIBS)

ifeq ($(OS),Windows_NT)
EXE := .exe
endif

BUILD := build
TARGET := game$(EXE)
TEST_TARGET := $(BUILD)/run_tests$(EXE)

SRC := $(wildcard src/*.cpp)
OBJ := $(SRC:src/%.cpp=$(BUILD)/src/%.o)

# Everything except main.cpp is linked into the unit tests
LIB_OBJ := $(filter-out $(BUILD)/src/main.o,$(OBJ))
TEST_SRC := $(wildcard tests/*.cpp)
TEST_OBJ := $(TEST_SRC:tests/%.cpp=$(BUILD)/tests/%.o)

.PHONY: all run test dist clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/src/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/tests/%.o: tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Itests -c $< -o $@

$(TEST_TARGET): $(LIB_OBJ) $(TEST_OBJ)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

# Self-contained folder: the game, assets/, and (on Windows) every DLL the
# game loads from the MSYS2 environment, so it starts outside the MSYS2 shell.
dist: $(TARGET)
	rm -rf dist
	mkdir -p dist
	cp $(TARGET) dist/
	cp -r assets dist/
	cp LICENSE README.md dist/
ifeq ($(OS),Windows_NT)
	ldd $(TARGET) | awk '{print $$3}' | grep -i -E '/(ucrt64|mingw64|clang64)/' | xargs -r -I{} cp {} dist/
endif
	@echo "dist/ is ready"

clean:
	rm -rf $(BUILD) dist $(TARGET)

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d)
