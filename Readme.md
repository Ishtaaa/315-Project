# Ctrl+Alt+Elite's Inventory Manager

Ctrl+Alt+Elite's Inventory Manager is a C++17 inventory management application developed for the COMP315 semester project. The system models products, warehouses, inventory operations, and concurrent customer order processing while protecting shared data with mutex-based synchronization.

The application includes a Dear ImGui dashboard built on SDL2 and OpenGL3. The dashboard provides an interactive way to demonstrate inventory operations, warehouse/network functionality, order success and failure, updated stock levels, and visible multi-threaded activity.

## Project Goals

- Model inventory items using object-oriented design, inheritance, and polymorphism.
- Store products and orders using STL containers and smart pointers.
- Process multiple customer orders concurrently using C++ threads.
- Prevent race conditions and inconsistent stock updates through synchronization.
- Demonstrate system behavior clearly through a GUI and test harness.
- Provide observable evidence for the final report and presentation rubric.

## Key Features

- Product inventory with add, remove, update, restock, search, sort, and display operations.
- Abstract `Product` base class with derived `Electronics` and `Food` product types.
- Polymorphic pricing through overridden `calculateFinalPrice()` methods.
- Product storage using `std::map<int, std::shared_ptr<Product>>`.
- Order history stored with STL containers.
- Multi-threaded order simulation using at least five concurrent worker threads.
- Thread-safe inventory and statistics updates using `std::mutex`, `std::lock_guard`, and scoped locking.
- Warehouse specialization rules for electronics, food, and general warehouses.
- Warehouse network lookup and routing for products across multiple warehouses.
- GUI output log showing thread IDs, order success/failure, and updated stock levels.
- Thread timeline visualization for concurrent order activity.
- Input validation and user-facing error messages in the GUI.

## Technology Stack

- Language: C++17
- GUI: Dear ImGui
- Windowing/Input: SDL2
- Rendering Backend: OpenGL3
- Build Environment: Code::Blocks project file with GCC/MinGW-compatible settings
- Concurrency: `std::thread`, `std::mutex`, `std::atomic`
- Data Structures: `std::map`, `std::vector`, `std::shared_ptr`

## Project Structure

```text
.
|-- main.cpp                         # Dear ImGui application and GUI workflows
|-- Product.h / Product.cpp          # Abstract product base class
|-- Electronics.h / Electronics.cpp  # Electronics product type
|-- Food.h / Food.cpp                # Food product type
|-- Order.h / Order.cpp              # Order representation and display logic
|-- InventoryManager.h / .cpp        # Core inventory operations and threaded orders
|-- Warehouse.h / Warehouse.cpp      # Warehouse-level storage and order processing
|-- WarehouseNetwork.h / .cpp        # Multi-warehouse lookup and network operations
|-- tests/
|   |-- test_phase2.cpp              # Local test harness
|   `-- build_test_phase2.bat        # Windows test build helper
|-- third_party/imgui/               # Vendored Dear ImGui source and backends
|-- Phase2_COMP315_CB.cbp            # Code::Blocks project file
|-- Comp315 Project - v2-1.pdf       # Project specification and rubric
`-- Final Project Report Template_v2.pdf
```

## Core Design

The system is structured around four main layers:

1. Product model layer: `Product` defines shared product fields and virtual behavior. `Electronics` and `Food` inherit from it and implement category-specific final price calculations.
2. Inventory layer: `InventoryManager` stores products by product ID and supports inventory operations, sorting, searching, restocking, order processing, and order statistics.
3. Warehouse layer: `Warehouse` stores products for a specific location and specialization. `WarehouseNetwork` coordinates multiple warehouses and can locate products across the network.
4. GUI/demo layer: `main.cpp` provides an interactive dashboard for executing inventory, warehouse, and network operations. It also visualizes concurrent order processing through an output log and thread timeline.

## Concurrency and Thread Safety

Concurrent order processing is a core requirement of the project. The system uses worker threads to simulate multiple customers placing orders at the same time.

Important synchronization points:

- Inventory access is protected by `inventoryMutex`.
- Order history updates are protected by `orderHistoryMutex`.
- Shared statistics are protected by `statsMutex`.
- Console logging is protected by `logMutex`.
- GUI worker events are transferred through a thread-safe event queue.

The critical stock update path checks product existence, validates quantity, checks available stock, and deducts stock while holding the inventory lock. This prevents two threads from deducting the same stock simultaneously and helps ensure product quantities do not become negative.

### How Concurrent Order Simulation Works

The concurrent simulation is started from the center panel of the GUI. The user selects the number of worker threads and the number of operations each thread should attempt. The GUI enforces a minimum of five threads so that the simulation aligns with the project specification.

When the simulation starts:

1. The application collects the product IDs currently available in the `InventoryManager`.
2. A worker record is created for each thread so that the GUI can track timing, operation count, and completion status.
3. Each `std::thread` runs `runWorker(...)` with its thread ID, the shared `InventoryManager`, the shared event queue, and the configured operation count.
4. Each worker randomly selects a product ID from the available inventory list.
5. The worker calls `InventoryManager::processOrder(productID, 1)`.
6. `processOrder(...)` locks the inventory while it checks stock and deducts quantity, so each order update is atomic from the perspective of other threads.
7. The worker reads the resulting stock level and pushes a `WEvent` into the thread-safe GUI event queue.
8. The main GUI loop drains the event queue, updates the output log, updates the thread timeline, and shows whether each order succeeded or failed.

This design keeps the order-processing logic in the inventory layer while the GUI remains responsible for display. The worker threads never draw directly to the GUI. They only push small event records into a locked queue, which prevents GUI race conditions and keeps rendering on the main thread.

The output log intentionally displays the thread ID, product ID, success/failure result, and updated stock level. This provides direct evidence for the final report and presentation that concurrent order processing is active and that stock levels remain consistent.

## GUI Overview

The GUI is divided into three main areas:

- Left operations panel: Inventory Manager, Warehouse, and Network operations.
- Center dashboard: thread simulation controls, order statistics, output log, and thread timeline.
- Right summary panel: live inventory snapshot, warehouse/network totals, and revenue summary.

The GUI demonstrates the rubric-required output evidence:

- Thread IDs
- Order success or failure
- Updated stock levels
- Visible concurrent behavior
- Inventory and order statistics

## Sample Data

The application loads sample data at startup:

- 18 products in the main inventory dashboard.
- Electronics, food, and general warehouse examples in the warehouse network.
- Enough products and stock to demonstrate successful orders, failed orders, low stock, restocking, and concurrent order processing.

This satisfies the final delivery requirement to handle at least 15 products and 20 orders.

## Build Instructions

### Code::Blocks

Open `Phase2_COMP315_CB.cbp` in Code::Blocks and build the `Debug` target.

The project file already includes:

- C++17 compiler setting
- pthread support
- Dear ImGui source files
- SDL2/OpenGL3 backend source files
- SDL2, GL, and dl linker entries for Linux-style environments

### Linux / MSYS2-Style Manual Build

From the project root:

```bash
g++ -std=c++17 -Wall -pthread \
  -Ithird_party/imgui \
  -Ithird_party/imgui/backends \
  -I/usr/include/SDL2 \
  main.cpp Product.cpp Electronics.cpp Food.cpp Order.cpp \
  Warehouse.cpp WarehouseNetwork.cpp InventoryManager.cpp \
  third_party/imgui/imgui.cpp \
  third_party/imgui/imgui_draw.cpp \
  third_party/imgui/imgui_widgets.cpp \
  third_party/imgui/imgui_tables.cpp \
  third_party/imgui/imgui_demo.cpp \
  third_party/imgui/backends/imgui_impl_sdl2.cpp \
  third_party/imgui/backends/imgui_impl_opengl3.cpp \
  -lSDL2 -lGL -ldl \
  -o CtrlAltEliteInventoryManager
```

Then run:

```bash
./CtrlAltEliteInventoryManager
```

### Dependencies

Install or provide:

- A C++17 compiler
- SDL2 development libraries
- OpenGL development libraries
- pthread support

Dear ImGui is already vendored in `third_party/imgui`.

## Running the Application

After launching the GUI:

1. Use the left tabs to choose Inventory Manager, Warehouse, or Network operations.
2. Use combo boxes and validated input fields to select products and quantities.
3. Use the center panel to start a concurrent order simulation.
4. Observe the output log for thread IDs, success/failure messages, and stock updates.
5. Observe the timeline to confirm multiple threads are active.
6. Use the right panel to monitor current inventory and system totals.

## Testing

The repository includes a standalone test harness in `tests/test_phase2.cpp`. It covers:

- Inventory CRUD operations
- Searching and sorting
- Single-threaded order processing
- Concurrent order simulation
- Warehouse product management
- Warehouse order processing
- Warehouse network lookup and routing
- Parallel warehouse-level orders

Manual Linux/MSYS2-style build:

```bash
g++ -std=c++17 -Wall -pthread \
  -I. \
  tests/test_phase2.cpp \
  Product.cpp Electronics.cpp Food.cpp Order.cpp \
  Warehouse.cpp WarehouseNetwork.cpp InventoryManager.cpp \
  -o phase2_tests
```

Run:

```bash
./phase2_tests
```

For final submission, the expected standard is that the GUI compiles cleanly and the test harness results are reviewed so that any failures are either fixed or clearly justified before the final report/demo.

## Rubric Alignment

The implementation is designed to support the COMP315 final delivery rubric:

- System functionality and correctness: product management, warehouse management, network lookup, and order processing are implemented. The GUI loads more than 15 products and can process more than 20 orders.
- Concurrency and thread safety: the order simulation uses multiple worker threads, shared inventory/statistics are protected with mutexes, and thread activity is visible in the GUI output log and timeline.
- STL and memory management: products are stored in STL containers, ownership uses `std::shared_ptr`, and manual `new`/`delete` are avoided in project logic.
- Report and presentation evidence: the GUI provides screenshots/output for thread IDs, stock changes, failures, and statistics. The code structure supports clear discussion of architecture, OOP, synchronization, and smart pointers.

## Known Limitations

- Inventory and orders are stored in memory; persistence across program runs is not required by the specification.
- Randomized concurrent order generation is intended for demonstration and testing rather than real demand forecasting.
- The GUI is a demonstration dashboard rather than a production logistics system.
- Database integration, authentication, and file-based inventory loading are outside the current project scope.

## Suggested Demo Flow

1. Launch the GUI and show the initial inventory count.
2. Add a valid product and show it in the inventory table.
3. Attempt an invalid operation to demonstrate error handling.
4. Place a normal order and show updated stock.
5. Attempt an order that fails due to insufficient stock.
6. Switch to Warehouse and Network tabs to demonstrate warehouse-specific operations.
7. Start the concurrent simulation with at least five threads.
8. Point out thread IDs, success/failure messages, stock changes, and the thread timeline.
9. Display final statistics.

## References

- COMP315 Project Specification: `Comp315 Project - v2-1.pdf`
- Final Report Template: `Final Project Report Template_v2.pdf`
- Dear ImGui: https://github.com/ocornut/imgui
- SDL2: https://www.libsdl.org/
- C++ reference: https://en.cppreference.com/
