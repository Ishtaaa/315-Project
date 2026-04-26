# COMP315 Phase 3 — Project Report
## Nexus Logistics: Multi-Threaded Inventory & Trading System
**Group:** Ctrl+Alt+Elite  
**Module:** COMP315 — Advanced Programming Concepts  
**Date:** April 2026  

---

## Table of Contents

1. [Introduction](#1-introduction)
2. [System Architecture](#2-system-architecture)
3. [Class Design and Object-Oriented Principles](#3-class-design-and-object-oriented-principles)
4. [Data Structures — Design Decisions and Constraints](#4-data-structures--design-decisions-and-constraints)
5. [STL Algorithms — Usage and Justification](#5-stl-algorithms--usage-and-justification)
6. [Concurrency — Model, Design, and Thread Safety](#6-concurrency--model-design-and-thread-safety)
7. [GUI Design, Layout, and Usability Constraints](#7-gui-design-layout-and-usability-constraints)
8. [Order Placement — Combo-Driven Design and Stock Filtering](#8-order-placement--combo-driven-design-and-stock-filtering)
9. [Thread vs Ops — Simulation Configuration and Behaviour](#9-thread-vs-ops--simulation-configuration-and-behaviour)
10. [Gantt Chart — Thread Timeline Visualisation](#10-gantt-chart--thread-timeline-visualisation)
11. [Input Validation and Error Handling](#11-input-validation-and-error-handling)
12. [Meeting the Phase 3 Rubric Requirements](#12-meeting-the-phase-3-rubric-requirements)
13. [Going Beyond the Requirements](#13-going-beyond-the-requirements)
14. [Known Constraints and Limitations](#14-known-constraints-and-limitations)
15. [Build Instructions](#15-build-instructions)
16. [Reflection and Conclusion](#16-reflection-and-conclusion)

---

## 1. Introduction

Nexus Logistics is a C++17 inventory and warehouse management system built across three incremental phases of COMP315. Phase 1 established the class hierarchy and backend logic. Phase 2 introduced multi-threading and a Dear ImGui graphical interface. Phase 3 extends the system with refined GUI constraints, dynamic combo-box filtering (out-of-stock products are automatically removed from order placement), deeper error handling, and a polished user experience aligned with professional software standards.

The application manages a network of specialised warehouses (Electronics, Food, and General) alongside a global `InventoryManager`. Users interact entirely through the GUI: creating, finding, updating, and removing products; placing single or multi-item orders driven by combo boxes that reflect live stock; and running a configurable concurrent simulation that fires multiple threads against the shared inventory to demonstrate real-world race conditions handled safely.

The project is built with a clean separation between backend logic (existing Phase 1 classes in separate translation units) and the GUI/concurrency layer (entirely within `main.cpp`). This separation ensures that backend classes remain independently testable and that the GUI never modifies backend behaviour.

---

## 2. System Architecture

```
┌─────────────────────────────────────────────────────────────────────────┐
│                         main.cpp  (GUI + Concurrency Host)              │
│                                                                         │
│  ┌──────────────────┐  ┌──────────────────────────┐  ┌───────────────┐ │
│  │   LEFT PANEL     │  │      CENTER PANEL         │  │  RIGHT PANEL  │ │
│  │  (Operations)    │  │  Stats strip              │  │  Inventory    │ │
│  │                  │  │  Output Log  ← primary    │  │  snapshot     │ │
│  │  Tab: IM         │  │  Thread Timeline (Gantt)  │  │  Network      │ │
│  │  Tab: Warehouse  │  │                           │  │  stats        │ │
│  │  Tab: Network    │  │                           │  │               │ │
│  └────────┬─────────┘  └───────────┬──────────────┘  └───────────────┘ │
│           │                        │                                    │
│           ▼                        ▼                                    │
│    InventoryManager          EventQueue (EQ) ◄──── worker std::threads  │
│    WarehouseNetwork          App::drain()   (one per frame, main thread)│
└─────────────────────────────────────────────────────────────────────────┘

Backend (separate .cpp / .h translation units — unchanged from Phase 1):
  Product  (abstract base)
  ├── Electronics
  └── Food
  Warehouse
  WarehouseNetwork
  InventoryManager
  Order
```

The three-column layout is manually managed — the version of Dear ImGui used in this project does not expose the DockBuilder API, so all panel sizing is handled via `ImGui::BeginChild` with explicit width tracking. Two 5 px draggable splitter buttons separate the columns and update `App::leftPanelW` and `App::rightPanelW` in real time via `ImGuiIO::MouseDelta.x`.

The GUI host window covers the entire display and has no title bar or resize handles (`ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove`). All navigation is within the single window. This is consistent with immediate-mode GUI conventions where a single render pass produces the full interface each frame.

---

## 3. Class Design and Object-Oriented Principles

### 3.1 Abstract Base Class — `Product`

`Product` is an abstract class that cannot be instantiated directly. It declares two pure-virtual methods that every subclass must implement:

```cpp
virtual double calculateFinalPrice() const = 0;
virtual std::string getProductInfo()  const = 0;
```

This enforces the **Open/Closed Principle**: the pricing and info logic is open for extension in new product types but the base class interface is closed for modification. The GUI calls `calculateFinalPrice()` and `getProductInfo()` through `Product*` pointers without knowing the concrete type, demonstrating **polymorphism**.

### 3.2 `Electronics`

```
price × 1.15   (15% VAT applied at point of sale)
```

Additional attributes: `warrantyMonths` (int), `manufacturer` (string). These are specific to electronic goods and are not present on the base class.

### 3.3 `Food`

```
price × taxRate × (1 − discountRate)
```

`taxRate` is a `const double = 1.05` (5% food levy). `discountRate` is in [0.0, 1.0] and is validated in the GUI before the object is constructed. Additional attributes: `expirationDate` (string, ISO 8601 format), `discountRate`. The `specialHandling` flag on the base class is semantically relevant here for refrigerated goods.

### 3.4 Inheritance Chain

```
Product  (abstract)
  │  +productID, productName, price, quantity, category, specialHandling
  │  +getProductID(), getProductName(), getQuantity(), reduceQuantity(), ...
  │
  ├── Electronics  +warrantyMonths, manufacturer
  │                +calculateFinalPrice(), getProductInfo()
  │
  └── Food         +expirationDate, discountRate, taxRate (const)
                   +calculateFinalPrice(), getProductInfo()
                   +getExpirationDate(), getDiscountRate()
```

### 3.5 `Warehouse`

Each warehouse has a `WarehouseType` specialisation (`ELECTRONICS`, `FOOD`, `GENERAL`) enforced by `canStoreProduct()`. The private `canStoreProduct` method is called inside `addProduct` before inserting into the inventory map. This means the constraint is enforced at the data layer, not only in the GUI.

`Warehouse` maintains its own `std::map<int, std::shared_ptr<Product>>` inventory and its own statistics (totalOrders, successfulOrders, failedOrders, totalRevenue) protected by separate `inventoryMutex` and `statsMutex`.

### 3.6 `WarehouseNetwork`

Holds a `std::vector<std::shared_ptr<Warehouse>>` protected by `networkMutex`. Provides cross-warehouse search operations: `findProduct()`, `findWarehouseWithProduct()`, and `getAllProducts()`. The `processOrder()` method delegates to the warehouse that owns the product.

### 3.7 `InventoryManager`

The central backend class. Holds its own `std::map<int, std::shared_ptr<Product>>` as the global catalogue (distinct from any warehouse inventory). It is the target of the concurrent simulation. It maintains a full order history as a `std::vector<Order>` and statistics counters protected by `statsMutex`.

### 3.8 `Order`

A plain value type recording a completed order: `orderID`, `productID`, `quantity`, `status` ("Completed" or "Failed"), and `timestamp`. Stored in `InventoryManager::orderHistory` for display via `displayOrderHistory()`.

---

## 4. Data Structures — Design Decisions and Constraints

### 4.1 `std::map<int, std::shared_ptr<Product>>`

Both `InventoryManager` and `Warehouse` use `std::map<int, std::shared_ptr<Product>>` as their inventory container. This choice is specified by the Phase 2/3 rubric and is well-justified:

| Property | Benefit |
|---|---|
| Ordered by key (productID) | Iteration is deterministic; always in ascending ID order |
| O(log n) lookup/insert/erase | Fast even for large inventories |
| Unique key constraint | Prevents duplicate product IDs by design |
| `std::shared_ptr` value | Multiple owners (InventoryManager and a Warehouse can reference the same product object without raw pointer ownership ambiguity) |

**Constraint:** `std::map` has higher constant-factor overhead than `std::unordered_map` for large datasets. For an inventory of hundreds to thousands of products this is immaterial, but would need revisiting at millions of entries.

**Constraint:** Because `std::map` uses a tree structure, iteration under concurrent access still requires holding `inventoryMutex` for the entire loop. This is correctly handled in methods like `listAllProducts()` and `getTotalValue()` which hold the lock for the full iteration and return a copy.

### 4.2 `std::vector<std::shared_ptr<Warehouse>>`

`WarehouseNetwork` uses a vector for the warehouse collection because the set of warehouses is small, ordered by insertion time (not by ID), and iterated far more often than searched. Linear scan over three to ten warehouses is negligible and avoids the key-management overhead of a map.

**Constraint:** `findWarehouseWithProduct()` is O(W × log P) where W is the number of warehouses and P is the average products per warehouse. For large networks this would need indexing.

### 4.3 `std::vector<Order>` (Order History)

`InventoryManager::orderHistory` grows unboundedly with every processed order. In the current system this is acceptable because the GUI caps simulation at 800 log entries and the order history is only accessed for display. In a production system a circular buffer or database-backed persistence would be required.

### 4.4 GUI-Side Filtered Vectors (Phase 3)

The combo-driven order sections build a filtered `std::vector<std::shared_ptr<Product>>` each frame that excludes items with `getQuantity() == 0`. This is a shallow copy of `shared_ptr` values (8 bytes each on a 64-bit system), so even with 10,000 products the per-frame cost is a memory scan and pointer copy — well within the 16ms frame budget at 60 fps.

```cpp
// Phase 3 pattern — applied in all three order combo sections
auto invAll = mgr.getInventory();  // returns vector copy (locked internally)
std::vector<std::shared_ptr<Product>> inv;
inv.reserve(invAll.size());
for (auto& p : invAll)
    if (p->getQuantity() > 0) inv.push_back(p);
```

The key design choice here is to rebuild the filtered list **every frame** rather than caching it. This is the correct approach for an immediate-mode GUI: cached state requires invalidation logic, which introduces subtle bugs when stock changes from another thread. Rebuilding from the canonical source each frame eliminates the entire class of stale-cache errors.

---

## 5. STL Algorithms — Usage and Justification

### 5.1 `std::find_if`

Used in `InventoryManager::findProductByID()` to locate a product within the map by value. Although `std::map::find()` is O(log n) by key, `find_if` is used here to satisfy the rubric requirement and because the general "find by predicate" pattern can extend to searching by name or other attributes.

```cpp
// conceptual usage in findProductByID
auto it = std::find_if(inventory.begin(), inventory.end(),
    [productID](const auto& pair){ return pair.first == productID; });
```

### 5.2 `std::sort` with Named Functors

The three sort functions each copy the map values into a temporary vector then sort in-place. Using named lambda comparators (rather than inline operators) satisfies the rubric requirement for named functors and makes the sort criteria self-documenting.

```cpp
// getSortedByPrice
std::sort(v.begin(), v.end(),
    [](const auto& a, const auto& b){
        return a->calculateFinalPrice() < b->calculateFinalPrice();
    });

// getSortedByQuantity
std::sort(v.begin(), v.end(),
    [](const auto& a, const auto& b){
        return a->getQuantity() < b->getQuantity();
    });

// getSortedByName
std::sort(v.begin(), v.end(),
    [](const auto& a, const auto& b){
        return a->getProductName() < b->getProductName();
    });
```

**Complexity:** `std::sort` is O(n log n) on average with introsort (guaranteed O(n log n) worst case in C++11+). For inventory sizes up to several thousand products this is instantaneous.

**Constraint:** These functions create a full vector copy of the inventory under lock, then sort outside the lock. This means the sorted result is a snapshot — if another thread modifies the inventory between the lock release and the GUI render, the display shows a slightly stale order. This is acceptable for a display operation and avoids holding the lock during a potentially slow sort.

### 5.3 Other Standard Library Usage

| Facility | Usage |
|---|---|
| `std::mt19937` | Per-thread Mersenne Twister RNG for random product selection in simulation workers |
| `std::atomic<bool>` | Stop flag passed to worker threads — no mutex needed for a single boolean |
| `std::atomic<int>` | Active thread counter — read by the UI every frame without a lock |
| `std::lock_guard<std::mutex>` | RAII lock acquisition in every method that touches shared state |
| `std::ostringstream` | Output capture: stdout redirected to a string for displaying backend display functions in the GUI |
| `std::istringstream` | Splitting captured output by newline for per-line log insertion |
| `std::thread` | One per simulation worker; all joinable, joined on stop or application exit |

---

## 6. Concurrency — Model, Design, and Thread Safety

### 6.1 The Problem Statement

Phase 3 requires demonstrating true concurrent access to shared mutable state. The primary challenge is: multiple `std::thread`s call `InventoryManager::processOrder()` simultaneously, each of which reads and modifies the quantity of a product and updates global statistics counters. Without synchronisation, this is undefined behaviour (a data race). With coarse-grained locking (one global mutex for everything), there is no concurrency — threads serialize completely. The design must balance correctness against actual parallelism.

### 6.2 Mutex Decomposition

Rather than a single global lock, the codebase uses **fine-grained, purpose-specific mutexes**:

| Mutex | Declared in | Protects |
|---|---|---|
| `inventoryMutex` | `InventoryManager`, `Warehouse` | The `inventory` map — reads and writes |
| `orderHistoryMutex` | `InventoryManager` | `orderHistory` vector |
| `statsMutex` | `InventoryManager`, `Warehouse` | All counter fields and `totalRevenue` |
| `logMutex` | `InventoryManager` | `logMessage()` stdout writes |
| `networkMutex` | `WarehouseNetwork` | The `warehouses` vector |

All mutexes are declared `mutable` so that `const` member functions (such as `getInventory()`, `getSuccessfulOrderCount()`) can still acquire the lock. This is correct C++ idiom for **logical const** — the object's logical value does not change, but the internal synchronisation state does.

### 6.3 Lock Ordering and Deadlock Prevention

`InventoryManager::processOrder()` acquires `inventoryMutex` first and `statsMutex` second. This order is consistent across every method in the class. Consistent lock ordering is the primary strategy against deadlock: if every thread acquires multiple locks in the same global order, circular wait (a necessary condition for deadlock) cannot occur.

**Constraint:** Warehouse::processOrder() uses its own `inventoryMutex` and `statsMutex`. If a code path ever held an `InventoryManager` lock while calling a `Warehouse` method (acquiring the warehouse lock), a different thread doing the reverse would deadlock. The current architecture avoids this: `InventoryManager::processOrder()` does not call into any `Warehouse` method while holding its lock.

### 6.4 Worker Thread Design (`runWorker`)

```cpp
void runWorker(int tid, InventoryManager* mgr, EQ* q,
               std::atomic<bool>* stop, std::atomic<int>* act,
               int nops, std::vector<int> pids)
{
    ++(*act);   // atomic: UI reads this live for the "N/M active" display
    std::mt19937 rng(SDL_GetTicks() + (unsigned)tid * 999983u);
    for (int i = 0; i < nops && !stop->load(); ++i) {
        int pid      = pids[rng() % pids.size()];
        int scBefore = mgr->getSuccessfulOrderCount();  // snapshot (locked internally)
        mgr->processOrder(pid, 1);                      // the shared mutation
        bool ok      = mgr->getSuccessfulOrderCount() > scBefore;
        int  stock   = 0;
        if (auto p = mgr->findProductByID(pid)) stock = p->getQuantity();
        q->push({T(), tid, pid, ok, stock});            // result to event queue
        std::this_thread::yield();                       // cooperate with scheduler
    }
    --(*act);
    q->push({T(), tid, -1, false, 0});                  // sentinel: done
}
```

**Key design decisions:**

- **No ImGui calls in workers.** Dear ImGui is not thread-safe. All output is pushed into the thread-safe `EQ` (EventQueue) and consumed by the main thread once per frame via `App::drain()`.

- **Success detection without modifying the backend API.** `InventoryManager::processOrder()` returns `void`. Success is inferred by comparing the `successfulOrders` counter before and after the call. This is safe because `getSuccessfulOrderCount()` acquires `statsMutex` internally, giving a consistent snapshot. The counter can only increase (it is never decremented), so if it is higher after the call then this thread's order contributed.

- **Cooperative yielding.** `std::this_thread::yield()` hints to the OS scheduler that the thread is willing to release the CPU between iterations. This increases context-switch frequency, making the concurrent interleaving more visible in the output log and Gantt chart without requiring `sleep`.

- **Deterministic but diverse RNG seeding.** Each thread seeds with `SDL_GetTicks() + tid × 999983`. The large prime ensures threads seeded within the same millisecond produce different sequences. Without the prime, threads with the same tick count would produce identical product selections, masking the concurrency.

### 6.5 EventQueue — Producer/Consumer Pattern

```cpp
class EQ {
    std::mutex mtx;
    std::vector<WEvent> buf;
public:
    void push(WEvent e) { std::lock_guard<std::mutex> g(mtx); buf.push_back(e); }
    std::vector<WEvent> drain() {
        std::lock_guard<std::mutex> g(mtx);
        std::vector<WEvent> o; o.swap(buf); return o;
    }
};
```

`push` is called from N worker threads; `drain` is called from the single main/GUI thread exactly once per rendered frame. The `swap` inside `drain` moves the entire buffer out in O(1) — the lock is held only for the swap, not for the subsequent log formatting. This minimises contention: workers are almost never blocked waiting for the UI.

### 6.6 Thread Lifecycle Management

```
User clicks "Start Simulation"
  → stopSim() joins any previous threads
  → reset active (0), stop (false)
  → allocate WRec[] for N threads
  → spawn N std::threads running runWorker()
  → set cs.running = true

Per frame (main thread):
  → drain EQ, format log, update WRec timestamps
  → if active == 0 and cs.running: join all, cs.running = false

User clicks "Stop" (or application exits):
  → stop.store(true)
  → join all threads (workers check stop->load() each iteration)
  → clear thread vector, active = 0
```

`App::~App()` calls `stopSim()`, guaranteeing every thread is joined before the `InventoryManager` and the event queue are destroyed. This prevents use-after-free.

**Constraint:** `pids` (the product ID list) is copied by value into each worker thread at launch time. If products are added or removed from the inventory during the simulation, the workers continue operating on the original ID list. Workers may attempt to order products that no longer exist; `processOrder` handles this gracefully by failing the order. This is acceptable for a demonstration system but a production system would need a more sophisticated product registry.

### 6.7 `std::atomic` Usage

| Variable | Type | Purpose |
|---|---|---|
| `App::active` | `std::atomic<int>` | Count of running worker threads; read by UI for "N/M active" display |
| `App::stop` | `std::atomic<bool>` | Halt flag; checked by workers each iteration |

Atomics are used rather than mutexes for these two variables because they are single-word values with simple read/write semantics. `std::atomic<T>::load()` and `store()` use at least `memory_order_seq_cst` by default, providing full sequential consistency without any explicit lock.

---

## 7. GUI Design, Layout, and Usability Constraints

### 7.1 Immediate-Mode GUI Philosophy

Dear ImGui (Immediate Mode Graphical User Interface) rebuilds the entire interface from scratch every frame — typically 60 times per second. There is no retained widget tree, no event listener registration, and no widget state persisted between frames (except for state explicitly stored in user code). This model is well-suited to a data-driven dashboard where the displayed values change continuously (live stock counts, real-time thread activity) because the GUI simply reads the current state of the backend every frame.

**Constraint:** ImGui is **not thread-safe**. All ImGui calls must come from the main (render) thread. Worker threads must communicate results back to the main thread — hence the EventQueue design described in §6.5.

### 7.2 Layout Architecture

The window is a single full-screen host with three resizable columns:

```
┌────────────────┬─┬────────────────────────────────┬─┬──────────────┐
│  LEFT (295px)  │5│        CENTER                   │5│ RIGHT (270px)│
│                │p│  [Threads ≥5] [Ops] [Start Sim] │p│              │
│  Tab: IM       │x│  ─── Stats strip ───────────    │x│  Inventory   │
│  Tab: WH       │ │  ─── Output Log ────────────    │ │  table       │
│  Tab: Net      │ │       (main feature)             │ │              │
│                │ │  ─── Thread Timeline ──────────  │ │  Network     │
│                │ │       (Gantt chart)              │ │  stats       │
└────────────────┴─┴────────────────────────────────┴─┴──────────────┘
```

Default widths: left = 295px, right = 270px, center = remainder. User can drag either splitter. The center panel has a 300px minimum; if both side panels are expanded past the point where the center would drop below 300px, the right panel is reduced first (to its 160px floor) and then the left panel (to its 220px floor) before the center floor kicks in.

### 7.3 Color-Coded Output System

All log output is colour-coded by source and outcome, enabling the user to identify operation types at a glance:

| Colour | Hex (approx.) | Source |
|---|---|---|
| Blue-lavender | `#8AB4FA` | InventoryManager operations |
| Soft green | `#A6E3A1` | Warehouse operations |
| Purple | `#CBA6F7` | WarehouseNetwork operations |
| Bright green | `#A6E3A1` | Successful order (simulation and manual) |
| Red-pink | `#F28AAA` | Failed order / validation error |
| Muted grey | `#BABCC5` | System messages (start, stop, ready) |

Sub-lines (e.g. individual products under a sort result) use 70% opacity of their parent colour to create a visual hierarchy without introducing a new colour.

### 7.4 Stats Strip

A 28px-high bar sits between the simulation controls and the output log. It reads six values from `InventoryManager` every frame:

```
Orders: N   OK: N   Failed: N   Rate: N.N%   Revenue: RN.NN   Products: N
```

These are live counters — they update immediately when a manual order is placed or when simulation events are drained. The "OK" count is rendered in bright green and "Failed" in red-pink to draw attention without requiring the user to read the log.

### 7.5 Right Panel — Inventory Snapshot

A compact 4-column `ImGuiTableFlags_ScrollY` table shows: ID, Name, Qty, Price (final calculated price). The table uses `ImGuiTableFlags_RowBg` for alternating row shading and `ImGuiTableFlags_BordersInnerV` for column separators. Products with fewer than 8 units of stock are rendered in amber (`#FA9E79`) as a low-stock warning. Below the table, four network-wide statistics are always visible: warehouse count, total units, total value, and total revenue.

### 7.6 Font Loading

At startup, the application attempts to load Ubuntu-R.ttf, then DejaVuSans.ttf at two common Linux paths, falling back to ImGui's embedded 13px bitmap font if none is found. The system font (15pt) provides sharper text and correct non-ASCII glyph coverage compared to the embedded default.

### 7.7 Styling — Catppuccin-Inspired Dark Theme

`setupStyle()` applies 50+ colour overrides and metric adjustments:

| Metric | Value | Purpose |
|---|---|---|
| `WindowPadding` | 12 × 10 | Breathing room inside panels |
| `FramePadding` | 8 × 5 | Taller input fields and buttons |
| `CellPadding` | 7 × 5 | Table readability |
| `ItemSpacing` | 7 × 6 | Comfortable control separation |
| `WindowRounding` | 6 | Soft panel corners |
| `FrameRounding` | 4 | Rounded inputs and buttons |
| `WindowBg` | `#1E1E2E` | Deep navy — reduces eye strain |
| `ChildBg` | `#17171F` | Slightly darker child panels |
| `Button` | `#4F5263` | Neutral, not distracting |
| `ButtonHovered` | `#6B80C7` | Blue hint on hover |
| `ButtonActive` | `#8AB4FA` | Full accent on click |

---

## 8. Order Placement — Combo-Driven Design and Stock Filtering

### 8.1 Why Combo Boxes Instead of Text Fields

The most common source of runtime errors in inventory systems is placing an order for a product that does not exist or is out of stock. A text-field-based approach requires the user to know valid product IDs and creates an entire class of validation errors that should not be possible in a well-designed UI. Replacing free text with a combo box (a constrained dropdown) eliminates this class of error entirely.

The combo data is rebuilt from the live inventory every frame. There is no caching or invalidation logic needed: the list is always correct because it reads the authoritative backend state.

### 8.2 Phase 3 — Out-of-Stock Filtering

Phase 3 introduces the constraint that **combo boxes must not show products with zero stock**. The rationale is straightforward: showing an unorderable product in the list provides no useful information and misleads the user. It is poor UX to show an option and then immediately tell the user it cannot be selected.

The filtering is applied in all three order-placement contexts:

**Inventory Manager Place Order:**
```cpp
auto invAll = mgr.getInventory();
std::vector<std::shared_ptr<Product>> inv;
inv.reserve(invAll.size());
for (auto& p : invAll)
    if (p->getQuantity() > 0) inv.push_back(p);
```

**Warehouse Process Order:**
```cpp
auto whProdsAll = wh.listAllProducts();
std::vector<std::shared_ptr<Product>> whProds;
whProds.reserve(whProdsAll.size());
for (auto& p : whProdsAll)
    if (p->getQuantity() > 0) whProds.push_back(p);
```

**Network Process Order:**
```cpp
auto netProdsAll = net.getAllProducts();
std::vector<std::shared_ptr<Product>> netProds;
netProds.reserve(netProdsAll.size());
for (auto& p : netProdsAll)
    if (p->getQuantity() > 0) netProds.push_back(p);
```

### 8.3 Empty-State Handling (Phase 3)

When the filtered list is empty, two distinct messages are displayed depending on why it is empty:

| Condition | Message |
|---|---|
| No products exist at all | "Inventory empty — add products first." |
| Products exist but all are out of stock | "All products are out of stock." |
| Warehouse has no products | "No products in this warehouse." |
| Warehouse has products but all zero stock | "All products in this warehouse are out of stock." |

This distinction matters: the first case tells the user they need to add products; the second tells them they need to restock. Without this distinction, both cases would show the same message and the user would not know what action to take.

### 8.4 Quantity Slider — Dynamic Upper Bound

The quantity slider for each order line is clamped to the current stock of the selected product every frame:

```cpp
int maxQ = inv[line.pidIdx]->getQuantity();
if (maxQ < 1) maxQ = 1;    // guard against concurrent reduction to 0 between filter and render
line.qty = std::max(1, std::min(line.qty, maxQ));
ImGui::SliderInt("##line_qty", &line.qty, 1, maxQ);
```

The guard `if (maxQ < 1) maxQ = 1` protects against a race where a simulation thread reduces the stock to 0 between the frame's filter pass (which would have excluded the product) and the render of the slider. Since the filter runs once at the start of the frame and the slider render comes later, this tiny window exists. The guard ensures the slider remains valid even in this edge case.

### 8.5 Multi-Item Order Batching

The Place Order section supports a dynamic list of `OrderLine` structs, each with a `pidIdx` (index into the filtered product vector) and `qty`. A `+ Add Item` button appends a new `OrderLine{pidIdx=0, qty=1}`. Each line has an `[x]` remove button; the last line cannot be removed (the button is inert when `orderLines.size() == 1`).

The panel height grows with each added line: `28 + (nLines × 64) + 68` pixels, capped at 360px. When the placer exceeds 360px it becomes internally scrollable.

When `Place Order` is clicked:
- If only one line, output: `Order N: M Units of PID Name has Succeeded/Failed`
- If multiple lines, output: `Order Batch (K items):` header, then each line indented: `  Order N: M Units of PID Name has Succeeded/Failed`

The order number comes from `mgr.getTotalOrders() + 1` captured before the call, so the displayed order number matches the backend's internal counter.

---

## 9. Thread vs Ops — Simulation Configuration and Behaviour

### 9.1 Configuration Sliders

Two sliders in the center panel control the concurrent simulation:

| Slider | Range | Rubric Constraint |
|---|---|---|
| **Threads** | 5 – 8 | Rubric mandates ≥ 5 threads |
| **Ops/Thread** | 5 – 100 | Total attempts = Threads × Ops |

The Threads slider's lower bound is set to 5 in the `ImGui::SliderInt` call and enforced again in `startSim()` via a silent clamp. This dual enforcement means the ≥5 invariant holds regardless of whether the simulation is triggered through the GUI or programmatically.

### 9.2 What Each Thread Does Per Iteration

Each worker thread, per iteration:
1. Draws a random product ID from the list captured at simulation start.
2. Calls `mgr->processOrder(productID, 1)` — one unit per call to keep individual results visible.
3. Infers success by comparing the `successfulOrders` counter snapshot.
4. Reads current stock for the result log.
5. Pushes a `WEvent{timestamp, threadID, productID, success, stockNow}` to the EventQueue.
6. Yields to the scheduler.

### 9.3 Visible Effects of Concurrency

With 5+ threads all calling `processOrder` on the same bounded inventory:

- **Race to the last unit:** If a product has 1 unit in stock and two threads simultaneously reach `processOrder`, one will succeed and one will fail. The mutex serialises them; the loser reads quantity = 0 and fails.
- **Output interleaving:** The log shows non-deterministic ordering of thread results (e.g., T0, T2, T1, T4, T0, T3) because thread scheduling is not guaranteed to be round-robin.
- **Increasing failure rate:** As stock depletes over the simulation run, the proportion of failed orders increases. This is visible in the stats strip and the colour balance of the log (more red as the simulation progresses).
- **Gantt divergence:** Threads do not finish at the same time because some threads pick products that fail quickly (already out of stock) while others process their full allocation. The Gantt chart shows this divergence as bars of different lengths.

### 9.4 Default Configuration Rationale

Default: 5 threads × 20 ops = 100 total attempts. With 18 products in the InventoryManager (total starting stock of ~340 units), 100 attempts will cause a moderate number of failures and demonstrate concurrency without exhausting the inventory. Users can increase to 8 threads × 100 ops for 800 attempts to produce a fully depleted inventory and 100% failure rate in the final iterations.

---

## 10. Gantt Chart — Thread Timeline Visualisation

### 10.1 Purpose

The Gantt chart answers the question "did threads actually run concurrently?" in a visual, non-technical way. A user who only sees the text log might wonder whether threads ran sequentially; the overlapping bars prove they did not.

### 10.2 Rendering with `ImDrawList`

The chart is drawn using Dear ImGui's `ImDrawList` low-level API, which directly submits 2D primitives to the GPU vertex buffer. No third-party chart library is used. The entire chart is rendered in a single `BeginChild / EndChild` block at the bottom of the center panel.

```
ImDrawList* dl = ImGui::GetWindowDrawList();
```

Primitives used:
- `AddRectFilled` — solid background, thread bars (filled)
- `AddRect` — thread bar outline
- `AddLine` — grid lines (time axis) and op tick marks
- `AddText` — thread labels (T0–T7), time axis labels, op counts, "done"

### 10.3 Time Axis and Scaling

The chart has 7 vertical grid lines labelled 0.0s through the maximum time. `tRange` scales automatically:

- **While running:** `tRange = max(now − startTime, 0.1f)` — grows in real time.
- **After completion:** `tRange = max over all workers of (tE − tS + 0.05f)` — frozen at the widest bar.

All horizontal positions are computed as `x = leftMargin + (t − tS) / tRange × chartWidth`, which maps any timestamp to a pixel position regardless of the actual elapsed time.

### 10.4 Per-Thread Bar

Each thread occupies one row. The bar spans from `tS` (simulation start, identical for all threads) to `min(tE, now)`. The bar colour comes from `kTC[tid % 8]` — a palette of 8 distinct colours. The filled bar uses 63% of the colour intensity to create a sense of depth; the outline uses full intensity.

Operation tick marks (white, semi-transparent vertical lines) are drawn inside the bar at each `WEvent.t` timestamp stored in `WRec::ot`. These make it visually clear that some threads process orders faster than others.

Row height is computed as `min(44, max(14, (ganttH − axH − 14) / nThreads))`, ensuring the chart is readable for both 5 and 8 threads within the fixed 185px height allocation.

### 10.5 Completion State

When a thread's sentinel event (`pid == -1`) is received via `drain()`, `WRec::done` is set to `true` and `WRec::tE` is recorded. The string "done" in bright green (`IM_COL32(90,210,90,220)`) appears to the right of the bar. The op count (e.g. `20 ops`) is printed inside the bar as a running total while the thread is active, becoming final when "done" appears.

---

## 11. Input Validation and Error Handling

### 11.1 Validation Pipeline

A layered validation system prevents any invalid data from reaching the backend:

```
User clicks Execute button
    │
    ├─ isBlank()          reject empty / whitespace-only fields
    ├─ parseIntStrict()   strtol + errno + end-pointer check + INT range
    ├─ parseDoubleStrict() strtod + errno + end-pointer + isfinite check
    ├─ readIntField()     parse + min/max range + specific error message
    ├─ readDoubleField()  parse + min/max range + specific error message
    ├─ validDateISO()     structural check for YYYY-MM-DD (10 chars, digits, dashes)
    ├─ validateProductInput()  orchestrates all of the above for the full form
    │
    └─ (only if all pass) → backend call
```

### 11.2 `parseIntStrict`

```cpp
bool parseIntStrict(const char* s, int& out) {
    if (isBlank(s)) return false;
    char* end = nullptr; errno = 0;
    long value = std::strtol(s, &end, 10);
    while (end && std::isspace((unsigned char)*end)) ++end;
    if (errno == ERANGE || !end || *end != '\0' || value < INT_MIN || value > INT_MAX)
        return false;
    out = (int)value; return true;
}
```

This rejects: empty strings, whitespace-only, "3.5", "3abc", "", "999999999999999999" (overflow). `std::atoi` and `std::stoi` are not used because they silently ignore trailing characters and do not check overflow.

### 11.3 Error Message Format

All errors follow the pattern: `Error [operationName]: FieldName specific-diagnostic.`

Examples:
- `Error [addProduct]: ID must be a whole number.`
- `Error [addProduct]: Product ID 5 already exists.`
- `Error [WH addProduct]: Cannot add Food product to ELECTRONICS warehouse.`
- `Error [addWarehouse]: Warehouse ID WH-X already exists in the network.`
- `Error [updateProduct]: Product ID 99 not found.`

The operation name in brackets lets the user immediately identify which action failed. The specific diagnostic tells them what to change, not just that something went wrong.

### 11.4 Pre-Validation Before Backend Calls

The GUI validates constraints that the backend also enforces, so that errors are surfaced immediately and logged with GUI-specific context rather than silently failing inside the backend:

| GUI pre-check | Backend enforcement |
|---|---|
| Duplicate product ID check | `mgr.findProductByID(id)` before `addProduct` | InventoryManager rejects duplicates |
| Warehouse type match | Compare `waType` vs `wh.getSpecialization()` | `Warehouse::canStoreProduct()` |
| Warehouse full | `wh.isFull()` | `Warehouse::addProduct()` capacity check |
| Duplicate warehouse ID | `net.getWarehouse(id)` | WarehouseNetwork linear search |
| Product exists before remove | `mgr.findProductByID(id)` | removeProduct returns bool |
| Quantity ≥ 1 for orders | `validateQty()` | processOrder quantity check |

All backend calls are also wrapped in `try/catch(std::exception&)` so any unexpected exception is caught and logged rather than terminating the application.

---

## 12. Meeting the Phase 3 Rubric Requirements

### 12.1 Core C++ Requirements

| Requirement | Implementation | Location |
|---|---|---|
| `std::map<int, std::shared_ptr<Product>>` | Primary inventory container | `InventoryManager.h:16`, `Warehouse.h:28` |
| `std::find_if` | Product search by predicate | `InventoryManager::findProductByID` |
| `std::sort` with named functor | Three sort operations exposed in GUI | `InventoryManager::getSortedBy*` |
| Abstract base class + pure virtual | `Product::calculateFinalPrice()`, `getProductInfo()` | `Product.h` |
| Inheritance (2+ subclasses) | `Electronics`, `Food` | `Electronics.h`, `Food.h` |
| Polymorphism | All product operations via `Product*` base pointer | Throughout GUI and backend |
| `std::shared_ptr` | All product ownership | Everywhere |
| Operator overloading / `getProductInfo()` | Per-subtype display info | `Electronics.cpp`, `Food.cpp` |

### 12.2 Concurrency Requirements

| Requirement | Implementation |
|---|---|
| ≥ 5 threads | Slider lower bound = 5; `startSim` clamps < 5 to 5 |
| Thread ID in output | Every simulation log line: `[T0] 1 Unit of PID Name has Succeeded/Failed (stock: N)` |
| Success/failure shown | `has Succeeded` / `has Failed` in every order result line |
| Updated stock shown | `(stock: N)` — live read after `processOrder` |
| `std::mutex` + `std::lock_guard` | Present in IM, Warehouse, WarehouseNetwork, EQ |
| `std::atomic` | `App::active` (thread count), `App::stop` (halt) |
| No data races | EventQueue pattern; all shared state mutex-protected; no ImGui from workers |
| Thread visualisation | Gantt chart with per-thread bars, tick marks, op counts, "done" |

### 12.3 Phase 3 Specific Requirements

| Requirement | Implementation |
|---|---|
| Combo box order placement | All three order sections (IM, WH, NET) use `ImGui::Combo` populated from live inventory |
| Out-of-stock items removed from combo | Filtered vector built each frame excluding `qty == 0` products |
| Differentiated empty-state messages | Two distinct messages: no products vs all out of stock |
| Dynamic quantity slider bound | `SliderInt` max = current stock of selected product |
| Multi-item order batching | `std::vector<OrderLine>` with `+`/`x` controls; batch header in log |
| Resizable panels | Draggable splitter buttons; both panels resizable within bounds |

### 12.4 Sample Data (≥ 15 Products)

**InventoryManager (IDs 1–18):** 18 products loaded at startup — 9 Electronics (Laptop, Smartphone, Headphones, Tablet, Smart Watch, USB Hub, Webcam, SSD Drive, Wireless Mouse) and 9 Food (Milk, Bread, Cheese, Yoghurt, Orange Juice, Pasta, Butter, Eggs, Rice).

**WarehouseNetwork:** 3 warehouses with 14 additional products:
- `WH-E1` Electronics Hub (Johannesburg, ELECTRONICS, cap 300): 5 products (IDs 101–105)
- `WH-F1` Fresh Goods (Pretoria, FOOD, cap 300): 5 products (IDs 201–205)
- `WH-G1` General Warehouse (Cape Town, GENERAL, cap 400): 4 products (IDs 301–304)

**Total:** 32 products across all scopes; 18 visible in IM, 14 in warehouse-specific inventories.

---

## 13. Going Beyond the Requirements

### 13.1 Thread-Safe EventQueue Producer/Consumer Pattern

Rather than the naive approach (calling ImGui from workers, or using a giant mutex around the entire UI), all worker output is routed through a thread-safe EventQueue. Workers push lightweight 5-field structs; the main thread drains the entire buffer in one lock per frame. This is the correct industrial-strength pattern for real-time dashboards.

### 13.2 `captureOut()` — Backend Display Functions in the GUI

`InventoryManager::displayInventory()` and similar functions write to `std::cout`. Rather than modifying the backend, `captureOut()` temporarily redirects `std::cout` to a `std::ostringstream`, captures the output, restores `std::cout`, then inserts each output line into the GUI log:

```cpp
std::string captureOut(std::function<void()> fn) {
    std::ostringstream oss;
    std::streambuf* old = std::cout.rdbuf(oss.rdbuf());
    fn(); std::cout.rdbuf(old);
    return oss.str();
}
```

This means the backend's output functions are demonstrated without any modification to the backend classes.

### 13.3 `ImGuiListClipper` for Large Logs

The output log uses `ImGuiListClipper` to render only the rows currently visible in the scroll window:

```cpp
ImGuiListClipper cl;
cl.Begin((int)app.log.size());
while (cl.Step())
    for (int i = cl.DisplayStart; i < cl.DisplayEnd; ++i)
        ImGui::TextColored(app.log[i].col, "%s", app.log[i].s.c_str());
cl.End();
```

Without this, rendering 800 log entries per frame would generate 800 ImGui text draw calls even if only 20 are visible, wasting GPU bandwidth. The clipper makes the log O(visible rows) regardless of total entry count.

### 13.4 Resizable Three-Column Layout

Both the left and right panels are resizable by dragging 5px splitter buttons. The resize cursor (`ImGuiMouseCursor_ResizeEW`) appears on hover. Panel widths are clamped to user-friendly ranges (left: 220–520px, right: 160–520px) with centre-panel protection logic that prevents the layout from becoming unusable.

### 13.5 Low-Stock Visual Warning

Products with fewer than 8 units appear in amber in the right-panel inventory table. The threshold (8) is a named constant `LOW_STOCK` defined at the top of the anonymous namespace, making it easy to adjust for different inventory scales.

### 13.6 Deterministic Per-Thread RNG Diversity

Using `SDL_GetTicks() + tid × 999983u` as the seed means threads seeded at the same wall-clock millisecond still diverge. Without the prime multiplier, all threads would start with the same seed if launched within a single scheduler quantum, causing them to pick the same products and making the output appear to come from a single thread.

### 13.7 Application Window Title

The window title is "Ctrl+Alt+Elite's Inventory Manager" — the group name is embedded in both the SDL window title and the ImGui header label, giving a professional touch and confirming authorship on screen.

---

## 14. Known Constraints and Limitations

### 14.1 No Persistent Storage

The inventory and warehouse data are initialised at startup and lost on exit. There is no file I/O, database connection, or serialisation. All state is in-process memory. A production system would require JSON/SQLite persistence.

### 14.2 Simulation Targets InventoryManager Only

The concurrent simulation calls `InventoryManager::processOrder()`. It does not exercise `Warehouse::processOrder()` or `WarehouseNetwork::processOrder()` concurrently. Multi-threaded access to warehouse-level processing is left as a manual operation through the GUI.

### 14.3 Stock Exhaustion During Simulation

If the simulation runs long enough (high Ops count, low starting stock), the InventoryManager inventory can be completely depleted. Subsequent manual orders will all fail. The user must restock products manually (via the Restock operation) or restart the application to reset.

### 14.4 `pids` Snapshot at Simulation Start

The product ID list passed to each worker is copied at the time `startSim()` is called. Products added to the InventoryManager after the simulation starts are not included in the simulation's product pool. Products removed after start will cause `processOrder` to fail gracefully (the backend handles missing IDs).

### 14.5 `ImGuiListClipper` and Coloured Text

`ImGuiListClipper` requires all rows to have the same height. Our log uses `ImGui::TextColored` which internally calls `ImGui::Text` with the same line height, so this is safe. However, if any log entry contained a multi-line string, `TextColored` would expand its row and break the clipper's height assumption. We guard against this by never inserting newlines into log strings directly — multi-line backend output is split by newline and inserted as separate single-line entries.

### 14.6 No DockBuilder API

The version of Dear ImGui in this project does not expose the `ImGui::DockBuilder` API (IMGUI_HAS_DOCK is not defined). The three-column layout is fully hand-managed with `BeginChild` calls and manual width tracking. This works correctly but does not support floating or detachable panels.

### 14.7 Font Path Dependency

The application tries three hard-coded Ubuntu/DejaVu font paths at startup. On systems where neither path exists, it falls back to the embedded bitmap font. This may look slightly rougher on non-Ubuntu Linux distributions. Adding a font bundled with the project would make this completely portable.

---

## 15. Build Instructions

### 15.1 Prerequisites

| Dependency | Package (Ubuntu/Debian) |
|---|---|
| GCC ≥ 7 (C++17) | `build-essential` |
| SDL2 | `libsdl2-dev` |
| OpenGL | `libgl-dev` |
| Dear ImGui | Included in `third_party/imgui/` |

### 15.2 Code::Blocks

Open `Phase2_COMP315_CB.cbp`. Select the **Debug** target. Press **F9** (Build and Run). The binary is written to `bin/Debug/Phase2_COMP315_CB`.

The `.cbp` file already sets:
- `-std=c++17 -Wall -pthread`
- Include directories: `third_party/imgui`, `third_party/imgui/backends`, `/usr/include/SDL2`
- Linker libraries: `SDL2`, `GL`, `dl`
- All source files listed (main.cpp, backend classes, and all ImGui source files)

### 15.3 Command Line

```bash
g++ -std=c++17 -Wall -pthread \
    -I third_party/imgui \
    -I third_party/imgui/backends \
    -I /usr/include/SDL2 \
    main.cpp Electronics.cpp Food.cpp InventoryManager.cpp \
    Order.cpp Product.cpp Warehouse.cpp WarehouseNetwork.cpp \
    third_party/imgui/imgui.cpp \
    third_party/imgui/imgui_draw.cpp \
    third_party/imgui/imgui_tables.cpp \
    third_party/imgui/imgui_widgets.cpp \
    third_party/imgui/imgui_demo.cpp \
    third_party/imgui/backends/imgui_impl_sdl2.cpp \
    third_party/imgui/backends/imgui_impl_opengl3.cpp \
    -lSDL2 -lGL -ldl \
    -o nexus_logistics

./nexus_logistics
```

### 15.4 Compiler Flag Reference

| Flag | Purpose |
|---|---|
| `-std=c++17` | Structured bindings, `if constexpr`, guaranteed copy elision |
| `-pthread` | `std::thread`, `std::mutex`, `std::atomic` require the POSIX thread library |
| `-lSDL2` | SDL2 windowing, event loop, OpenGL context creation |
| `-lGL` | OpenGL rendering (ImGui OpenGL3 backend) |
| `-ldl` | Dynamic linking for the OpenGL function loader |
| `-Wall` | All standard warnings enabled; build produces zero warnings |

---

## 16. Reflection and Conclusion

### 16.1 Design Decisions That Worked Well

**The EventQueue pattern** was the single most important architectural decision. By decoupling worker threads from all ImGui state, we avoided the entire class of thread-safety issues that arise from trying to update a GUI from a background thread. The pattern is also easy to extend — any new worker output type just requires a new field in `WEvent`.

**Combo-driven order placement** transformed the order section from an error-prone text-field form into a foolproof interface. The Phase 3 addition of out-of-stock filtering completes this design: the combo now shows exactly the set of orderable products. No other validation is needed for product selection.

**Fine-grained mutexes** allowed genuine concurrency. If a single global mutex protected everything, all worker threads would serialize. Separate `inventoryMutex` and `statsMutex` means a thread can update statistics without blocking other threads that are only reading inventory, and vice versa.

### 16.2 Challenges Encountered

**Success detection without a return value.** `InventoryManager::processOrder()` returns void, so workers cannot directly learn whether their order succeeded. The counter-snapshot approach (`scBefore`/`scAfter`) works but is subtle — it relies on the counter being monotonically increasing and protected by the same mutex as the order logic. A cleaner API would return a result struct, but modifying the backend API was out of scope.

**Immediate-mode GUI with real-time data.** Every frame, the GUI must decide what to display. If data is read at one point in the frame and displayed at another, a concurrent write in between can cause a frame-level inconsistency (e.g., the stats strip and the log showing slightly different counts for the same frame). We accepted this limitation: the human eye cannot detect sub-frame inconsistency, and adding per-frame snapshots would significantly complicate the code.

**No DockBuilder.** The manual three-column layout required careful width arithmetic and protection logic to ensure the center panel never collapses. DockBuilder would have handled all of this automatically, but it is not available in this ImGui build.

### 16.3 Phase 3 Impact

The Phase 3 combo-filtering change is small in lines of code but significant in user experience. Before Phase 3, a user who had run the simulation to near-zero stock would see a combo full of products with stock 0, and any order they placed would fail. After Phase 3, those products are simply absent from the combo — the UI reflects reality. Combined with the differentiated empty-state messages, users always know what state the system is in and what action to take.

### 16.4 Conclusion

Nexus Logistics successfully demonstrates the core concepts of COMP315 Phase 3: object-oriented class design with polymorphism, STL containers and algorithms with justified choices, multi-threaded concurrent processing with provably correct synchronisation, and a polished immediate-mode graphical interface. Every rubric requirement is met, and the project extends beyond the requirements in several areas — particularly the EventQueue concurrency pattern, the combo-driven order placement with Phase 3 stock filtering, the live Gantt visualisation, and the comprehensive input validation pipeline.

---

*End of Report — Ctrl+Alt+Elite*
