# KUET Rickshaw Rush - browser build
#
# Compiles the game (../src, ../include) to WebAssembly. SFML's own
# shape, text, font and image code is used as is; backend/ replaces its OpenGL,
# window, keyboard and audio code with browser versions.
#
# Needs the Emscripten SDK on PATH (https://emscripten.org), curl and make.
#
#   make          build the site into dist/
#   make serve    build, then serve it at http://localhost:8000
#   make clean    remove build output (keeps downloaded libraries)

SFML_VERSION   := 3.0.2
SFML_SHA256    := 0034e05f95509e5d3fb81b1625713e06da7b068f210288ce3fd67106f8f46995
SODIUM_VERSION := 1.0.20
SODIUM_SHA256  := 8e5aeca07a723a27bbecc3beef14b0068d37e7fc0e97f51b3f1c82d2a58005c1

DEPS   := deps
BUILD  := build
DIST   := dist
PAGE   := index.html theme.css controller.css controller.js leaderboard.css leaderboard.js accounts.js \
          petals.svg fringe.svg share.jpg $(wildcard fonts/*)
SFML   := $(DEPS)/SFML-$(SFML_VERSION)
SODIUM := $(DEPS)/sodium

CXX      := em++
CXXFLAGS := -std=c++17 -O2 -fexceptions -sUSE_FREETYPE=1 -MMD -MP
INCLUDES := -Iinclude -I../include -I$(SFML)/include -I$(SODIUM)/include

# main() is one long loop, but a browser needs control back after every frame.
# Asyncify lets main() pause inside window.display(); only the functions on that path
# are instrumented, so the rest of the game runs at full speed. (It needs
# -fexceptions: Asyncify can't pause a function that uses wasm exceptions.)
ASYNCIFY_ONLY := '-sASYNCIFY_ONLY=["main","dynCall_vi","sf::Window::display()"]'

LDFLAGS  := -O2 -fexceptions -sUSE_FREETYPE=1 \
            -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 $(ASYNCIFY_ONLY) \
            -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 \
            -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=1MB -sEXIT_RUNTIME \
            -sENVIRONMENT=web -sEXPORTED_RUNTIME_METHODS=FS,callMain,HEAP16,UTF8ToString \
            --embed-file ../assets/fonts@/game/assets/fonts

# Parts of SFML that need no platform code
SFML_SRC := $(addprefix System/,Clock Err FileInputStream MemoryInputStream String Utils Vector2) \
            $(addprefix Graphics/,BlendMode CircleShape ConvexShape Font Image RectangleShape RenderStates \
              Shape Sprite StencilMode Text Transform Transformable VertexArray View)

GAME_OBJ    := $(patsubst ../src/%.cpp,$(BUILD)/game/%.o,$(wildcard ../src/*.cpp))
BACKEND_OBJ := $(patsubst backend/%.cpp,$(BUILD)/backend/%.o,$(wildcard backend/*.cpp))
SFML_OBJ    := $(SFML_SRC:%=$(BUILD)/sfml/%.o)
OBJ         := $(GAME_OBJ) $(BACKEND_OBJ) $(SFML_OBJ)

MAKEFLAGS += --no-builtin-rules

.PHONY: all serve clean

all: $(DIST)/neon-rickshaw.jpg $(DIST)/game.js $(PAGE:%=$(DIST)/%) $(DIST)/assets/bg\ music.mp3

$(DIST)/game.js: $(OBJ) $(wildcard ../assets/fonts/*)
	@mkdir -p $(DIST)
	$(CXX) $(LDFLAGS) $(OBJ) $(SODIUM)/lib/libsodium.a -o $@

# The page gives it to the game once it has loaded
$(DIST)/neon-rickshaw.jpg: ../assets/images/neon-rickshaw.jpg
	@mkdir -p $(DIST)
	cp $< $@

$(PAGE:%=$(DIST)/%): $(DIST)/%: %
	@mkdir -p $(dir $@)
	cp $< $@

# Smaller copy of the game's music (128 kbit/s): 10 MB to download instead of 24
$(DIST)/assets/bg\ music.mp3: bg\ music.mp3
	@mkdir -p $(DIST)/assets
	cp "$<" "$@"

$(BUILD)/game/%.o: ../src/%.cpp | $(SFML) $(SODIUM)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/backend/%.o: backend/%.cpp | $(SFML) $(SODIUM)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -Wall -Wextra $(INCLUDES) -c $< -o $@

$(SFML_OBJ): $(BUILD)/sfml/%.o: | $(SFML)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -I$(SFML)/src -isystem $(SFML)/extlibs/headers/stb_image \
		-isystem $(SFML)/extlibs/headers/qoi -c $(SFML)/src/SFML/$*.cpp -o $@

# Pinned library sources, checked against known hashes
$(SFML):
	@mkdir -p $(DEPS)
	curl -fsSL -o $(DEPS)/sfml.tar.gz https://github.com/SFML/SFML/archive/refs/tags/$(SFML_VERSION).tar.gz
	echo "$(SFML_SHA256)  $(DEPS)/sfml.tar.gz" | sha256sum -c -
	tar -xzf $(DEPS)/sfml.tar.gz -C $(DEPS)

$(SODIUM):
	@mkdir -p $(DEPS)
	curl -fsSL -o $(DEPS)/sodium.tar.gz https://github.com/jedisct1/libsodium/archive/refs/tags/$(SODIUM_VERSION)-RELEASE.tar.gz
	echo "$(SODIUM_SHA256)  $(DEPS)/sodium.tar.gz" | sha256sum -c -
	tar -xzf $(DEPS)/sodium.tar.gz -C $(DEPS)
	cd $(DEPS)/libsodium-$(SODIUM_VERSION)-RELEASE && \
		emconfigure ./configure --disable-shared --disable-ssp --disable-asm --disable-pie --prefix=$(abspath $(SODIUM)) && \
		emmake $(MAKE) -C src install

serve: all
	cd $(DIST) && python3 -m http.server 8000

clean:
	rm -rf $(BUILD) $(DIST)

-include $(OBJ:.o=.d)
