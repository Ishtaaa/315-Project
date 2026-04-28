# ==============================================================================
# Makefile for Ctrl+Alt+Elite's Inventory Manager
# Supports: native Linux build, Windows cross-compile (MinGW), and test build
# ==============================================================================

# Project settings
PROJECT_NAME = Phase2_COMP315_CB
VERSION = 2.0
CXX_STANDARD = c++17

# Output targets
TARGET_LINUX   = CtrlAltEliteInventoryManager
TARGET_WINDOWS = Phase2_COMP315_CB.exe
TARGET_TEST    = phase2_tests

# Directories
IMGUI_DIR      = third_party/imgui
IMGUI_BACKENDS = $(IMGUI_DIR)/backends
SDL2_DIR       = third_party/SDL2
TEST_DIR       = tests
BUILD_DIR      = build

# Source files - core
CORE_SOURCES = \
	main.cpp \
	Product.cpp \
	Electronics.cpp \
	Food.cpp \
	Order.cpp \
	Warehouse.cpp \
	WarehouseNetwork.cpp \
	InventoryManager.cpp

# ImGui sources
IMGUI_SOURCES = \
	$(IMGUI_DIR)/imgui.cpp \
	$(IMGUI_DIR)/imgui_draw.cpp \
	$(IMGUI_DIR)/imgui_widgets.cpp \
	$(IMGUI_DIR)/imgui_tables.cpp \
	$(IMGUI_DIR)/imgui_demo.cpp \
	$(IMGUI_BACKENDS)/imgui_impl_sdl2.cpp \
	$(IMGUI_BACKENDS)/imgui_impl_opengl3.cpp

ALL_SOURCES = $(CORE_SOURCES) $(IMGUI_SOURCES)

# Common includes (no SDL path — each target adds its own)
INCLUDES_COMMON = \
	-I. \
	-I$(IMGUI_DIR) \
	-I$(IMGUI_BACKENDS)

# ==============================================================================
# Linux native build
# ==============================================================================

CXX_LINUX      = g++
INCLUDES_LINUX = $(INCLUDES_COMMON) -I/usr/include/SDL2
CXXFLAGS_LINUX = -std=$(CXX_STANDARD) -Wall -Wextra -O2 $(INCLUDES_LINUX)
LDFLAGS_LINUX  = -pthread
LIBS_LINUX     = -lSDL2 -lGL -ldl

# ==============================================================================
# Windows cross-compile (MinGW-w64 from Linux)
# ==============================================================================

CXX_MINGW       = x86_64-w64-mingw32-g++
INCLUDES_MINGW  = $(INCLUDES_COMMON) -I$(SDL2_DIR)/include/SDL2
CXXFLAGS_MINGW  = -std=$(CXX_STANDARD) -Wall -Wextra -O2 $(INCLUDES_MINGW)
LDFLAGS_MINGW   = -pthread -L$(SDL2_DIR)/lib -mwindows
LIBS_MINGW      = -lmingw32 -lSDL2main -lSDL2 -lopengl32 \
                  -lgdi32 -luser32 -lkernel32 -limm32 \
                  -lole32 -loleaut32 -lversion -lwinmm -lsetupapi

# ==============================================================================
# Phony targets
# ==============================================================================

.PHONY: all linux windows test clean distclean help install-deps check-mingw check-linux

all: linux

# ==============================================================================
# Linux native build
# ==============================================================================

linux: check-linux
	@mkdir -p $(BUILD_DIR)
	@echo "=== Building Linux executable: $(TARGET_LINUX) ==="
	$(CXX_LINUX) $(CXXFLAGS_LINUX) $(LDFLAGS_LINUX) $(ALL_SOURCES) $(LIBS_LINUX) \
	    -o $(BUILD_DIR)/$(TARGET_LINUX)
	@echo "Build complete: $(BUILD_DIR)/$(TARGET_LINUX)"

# ==============================================================================
# Windows cross-compile
# ==============================================================================

windows: check-mingw
	@mkdir -p $(BUILD_DIR)
	@echo "=== Building Windows executable: $(TARGET_WINDOWS) ==="
	$(CXX_MINGW) $(CXXFLAGS_MINGW) $(LDFLAGS_MINGW) $(ALL_SOURCES) $(LIBS_MINGW) \
	    -o $(BUILD_DIR)/$(TARGET_WINDOWS)
	@cp $(SDL2_DIR)/lib/SDL2.dll $(BUILD_DIR)/ 2>/dev/null || \
	    cp SDL2.dll $(BUILD_DIR)/SDL2.dll 2>/dev/null || \
	    echo "Note: copy SDL2.dll to build/ manually for Windows distribution"
	@echo "Build complete: $(BUILD_DIR)/$(TARGET_WINDOWS)"

# ==============================================================================
# Test build (Linux only, no GUI)
# ==============================================================================

test: check-linux
	@mkdir -p $(BUILD_DIR)
	@echo "=== Building tests ==="
	$(CXX_LINUX) $(CXXFLAGS_LINUX) $(LDFLAGS_LINUX) \
	    $(TEST_DIR)/test_phase2.cpp $(filter-out main.cpp,$(CORE_SOURCES)) \
	    $(LIBS_LINUX) -o $(BUILD_DIR)/$(TARGET_TEST)
	@echo "Running tests..."
	./$(BUILD_DIR)/$(TARGET_TEST)

# ==============================================================================
# Clean
# ==============================================================================

clean:
	@echo "Cleaning build artifacts..."
	@rm -rf $(BUILD_DIR)
	@echo "Clean complete"

distclean: clean
	@find . -name "*.o" -delete
	@find . -name "*.a" -not -path "*/third_party/*" -delete

# ==============================================================================
# Dependency / sanity checks
# ==============================================================================

check-linux:
	@command -v $(CXX_LINUX) >/dev/null 2>&1 || \
	    (echo "Error: g++ not found. Install: sudo apt install build-essential"; exit 1)
	@pkg-config --exists sdl2 2>/dev/null || \
	    (echo "Error: SDL2 dev headers not found. Install: sudo apt install libsdl2-dev"; exit 1)
	@pkg-config --exists gl 2>/dev/null || \
	    (echo "Error: OpenGL dev headers not found. Install: sudo apt install libgl-dev"; exit 1)

check-mingw:
	@command -v $(CXX_MINGW) >/dev/null 2>&1 || \
	    (echo "Error: MinGW not found. Install: sudo apt install mingw-w64"; exit 1)
	@test -f $(SDL2_DIR)/include/SDL2/SDL.h || \
	    (echo "Error: third_party/SDL2 headers missing. Unzip SDL2-devel-*-mingw.tar.gz there."; exit 1)
	@test -f $(SDL2_DIR)/lib/libSDL2.a || \
	    (echo "Error: third_party/SDL2/lib missing. Unzip SDL2-devel-*-mingw.tar.gz there."; exit 1)

install-deps:
	@echo "Installing Linux build dependencies..."
	sudo apt update
	sudo apt install -y build-essential mingw-w64 libsdl2-dev libgl-dev pkg-config

# ==============================================================================
# Help
# ==============================================================================

help:
	@echo "$(PROJECT_NAME) v$(VERSION) — Makefile targets"
	@echo ""
	@echo "  make / make linux    Build native Linux executable"
	@echo "  make windows         Cross-compile Windows .exe (requires mingw-w64)"
	@echo "  make test            Build and run unit tests (Linux)"
	@echo "  make clean           Remove build/ directory"
	@echo "  make distclean       Clean + remove stray .o/.a files"
	@echo "  make install-deps    Install apt dependencies (Linux)"
	@echo ""
	@echo "Outputs:"
	@echo "  $(BUILD_DIR)/$(TARGET_LINUX)   — Linux binary"
	@echo "  $(BUILD_DIR)/$(TARGET_WINDOWS) — Windows binary (+ SDL2.dll)"
	@echo "  $(BUILD_DIR)/$(TARGET_TEST)    — Test runner"
