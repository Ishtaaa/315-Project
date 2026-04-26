# ==============================================================================
# Makefile for Ctrl+Alt+Elite's Inventory Manager
# Supports: native Linux build, Windows cross-compile (MinGW), and test build
# ==============================================================================

# Project settings
PROJECT_NAME = Phase2_COMP315_CB
VERSION = 2.0
CXX_STANDARD = c++17

# Output targets
TARGET_LINUX = CtrlAltEliteInventoryManager
TARGET_WINDOWS = Phase2_COMP315_CB.exe
TARGET_TEST = phase2_tests

# Directories
IMGUI_DIR = third_party/imgui
IMGUI_BACKENDS = $(IMGUI_DIR)/backends
TEST_DIR = tests
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj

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

# All sources
ALL_SOURCES = $(CORE_SOURCES) $(IMGUI_SOURCES)

# Include paths - common
INCLUDES = \
	-I. \
	-I$(IMGUI_DIR) \
	-I$(IMGUI_BACKENDS)

# ==============================================================================
# Linux Native Build
# ==============================================================================

CXX_LINUX = g++
CXXFLAGS_LINUX = -std=$(CXX_STANDARD) -Wall -Wextra -O2 $(INCLUDES)
LDFLAGS_LINUX = -pthread
LIBS_LINUX = -lSDL2 -lGL -ldl

# ==============================================================================
# Windows Cross-Compile (MinGW)
# ==============================================================================

CXX_MINGW = x86_64-w64-mingw32-g++
CXXFLAGS_MINGW = -std=$(CXX_STANDARD) -Wall -Wextra -O2 $(INCLUDES) \
	-I/usr/x86_64-w64-mingw32/include/SDL2
LDFLAGS_MINGW = -pthread -L/usr/x86_64-w64-mingw32/lib
LIBS_MINGW = -lmingw32 -lSDL2main -lSDL2 -lopengl32 -lgdi32 -luser32 -lkernel32

# ==============================================================================
# Phony targets (don't correspond to files)
# ==============================================================================

.PHONY: all linux windows test clean help install-deps

# ==============================================================================
# Default target
# ==============================================================================

all: linux

# ==============================================================================
# Linux native build
# ==============================================================================

linux: $(TARGET_LINUX)

$(TARGET_LINUX): $(ALL_SOURCES)
	@mkdir -p $(BUILD_DIR)
	@echo "=== Building Linux executable: $(TARGET_LINUX) ==="
	$(CXX_LINUX) $(CXXFLAGS_LINUX) $(LDFLAGS_LINUX) $^ $(LIBS_LINUX) -o $(BUILD_DIR)/$@
	@echo "✓ Build complete: $(BUILD_DIR)/$(TARGET_LINUX)"

# ==============================================================================
# Windows cross-compile build
# ==============================================================================

windows: check-mingw $(TARGET_WINDOWS)

$(TARGET_WINDOWS): $(ALL_SOURCES)
	@mkdir -p $(BUILD_DIR)
	@echo "=== Building Windows executable: $(TARGET_WINDOWS) ==="
	$(CXX_MINGW) $(CXXFLAGS_MINGW) $(LDFLAGS_MINGW) $^ $(LIBS_MINGW) -o $(BUILD_DIR)/$@
	@echo "✓ Build complete: $(BUILD_DIR)/$(TARGET_WINDOWS)"

# ==============================================================================
# Test build
# ==============================================================================

test: $(TARGET_TEST)

$(TARGET_TEST): $(TEST_DIR)/test_phase2.cpp $(CORE_SOURCES)
	@mkdir -p $(BUILD_DIR)
	@echo "=== Building test executable: $(TARGET_TEST) ==="
	$(CXX_LINUX) $(CXXFLAGS_LINUX) $(LDFLAGS_LINUX) $^ $(LIBS_LINUX) -o $(BUILD_DIR)/$@
	@echo "✓ Build complete: $(BUILD_DIR)/$(TARGET_TEST)"
	@echo "Running tests..."
	@./$(BUILD_DIR)/$(TARGET_TEST)

# ==============================================================================
# Cleaning
# ==============================================================================

clean:
	@echo "Cleaning build artifacts..."
	@rm -rf $(BUILD_DIR)
	@echo "✓ Clean complete"

distclean: clean
	@echo "Full distclean: removing all generated files..."
	@find . -name "*.o" -delete
	@find . -name "*.a" -delete
	@find . -name "*.so" -delete

# ==============================================================================
# Dependency checking
# ==============================================================================

check-mingw:
	@command -v $(CXX_MINGW) >/dev/null 2>&1 || \
		(echo "Error: MinGW compiler not found: $(CXX_MINGW)"; \
		 echo "Install with: sudo apt install mingw-w64"; exit 1)
	@echo "✓ MinGW compiler found: $$(which $(CXX_MINGW))"

check-linux:
	@command -v $(CXX_LINUX) >/dev/null 2>&1 || \
		(echo "Error: GCC not found"; exit 1)
	@echo "✓ GCC compiler found: $$(which $(CXX_LINUX))"

# ==============================================================================
# Installation and setup
# ==============================================================================

install-deps:
	@echo "Installing dependencies on Pop OS/Ubuntu..."
	@sudo apt update
	@sudo apt install -y build-essential mingw-w64 libsdl2-dev libgl-dev

help:
	@echo "$(PROJECT_NAME) v$(VERSION) - Makefile targets"
	@echo ""
	@echo "Usage: make [TARGET]"
	@echo ""
	@echo "Targets:"
	@echo "  all              Build Linux executable (default)"
	@echo "  linux            Build native Linux executable"
	@echo "  windows          Build Windows .exe (requires MinGW)"
	@echo "  test             Build and run tests"
	@echo "  clean            Remove build artifacts"
	@echo "  distclean        Complete clean including object files"
	@echo "  install-deps     Install required dependencies"
	@echo "  help             Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make                        # Build Linux executable"
	@echo "  make windows                # Cross-compile to Windows .exe"
	@echo "  make test                   # Build and run tests"
	@echo "  make install-deps           # Install build dependencies"
	@echo ""
	@echo "Output:"
	@echo "  Linux .exe:   build/$(TARGET_LINUX)"
	@echo "  Windows .exe: build/$(TARGET_WINDOWS)"
	@echo "  Test binary:  build/$(TARGET_TEST)"
