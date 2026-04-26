#include <iostream>
#include <vector>
#include <memory>
#include <thread>
#include <chrono>
#include <string>
#include <algorithm>

#include "../InventoryManager.h"
#include "../Warehouse.h"
#include "../WarehouseNetwork.h"
#include "../Electronics.h"
#include "../Food.h"

// ─────────────────────────────────────────────
//  Test harness
// ─────────────────────────────────────────────

static int passed = 0;
static int failed = 0;

// Prints PASS / FAIL, updates counters, returns false on failure so callers can
// bail out of a section early without killing the whole run.
static bool check(bool condition, const std::string& label) {
    if (condition) {
        std::cout << "  [PASS] " << label << std::endl;
        ++passed;
    } else {
        std::cout << "  [FAIL] " << label << std::endl;
        ++failed;
    }
    return condition;
}

static void section(const std::string& title) {
    std::cout << "\n--- " << title << " ---" << std::endl;
}

// ─────────────────────────────────────────────
//  Sample data helpers
// ─────────────────────────────────────────────

// Returns a small but varied set of products for use across multiple tests.
static std::vector<std::shared_ptr<Product>> makeSampleProducts() {
    return {
        std::make_shared<Electronics>(1,  "Laptop",       1200.00, 10, "Electronics", false, 24, "Dell"),
        std::make_shared<Electronics>(2,  "Smartphone",    800.00, 20, "Electronics", false, 12, "Samsung"),
        std::make_shared<Electronics>(3,  "Tablet",        500.00,  5, "Electronics", false, 12, "Apple"),
        std::make_shared<Electronics>(4,  "Headphones",    150.00, 30, "Electronics", false,  6, "Sony"),
        std::make_shared<Electronics>(5,  "Smart Watch",   300.00, 15, "Electronics", false, 12, "Garmin"),
        std::make_shared<Food>(6,  "Apple",           0.50, 100, "Food", false, "2026-12-31", 0.0),
        std::make_shared<Food>(7,  "Milk",            1.20,  50, "Food", false, "2026-06-01", 0.1),
        std::make_shared<Food>(8,  "Bread",           2.00,  40, "Food", false, "2026-04-10", 0.0),
        std::make_shared<Food>(9,  "Orange Juice",    3.50,  25, "Food", false, "2026-05-15", 0.05),
        std::make_shared<Food>(10, "Cheese",          5.00,  20, "Food", true,  "2026-07-01", 0.15),
    };
}

// ─────────────────────────────────────────────
//  Section 1 — InventoryManager: basic operations
// ─────────────────────────────────────────────

static bool testInventoryBasicOps() {
    section("1. InventoryManager — Basic Operations");

    InventoryManager mgr(makeSampleProducts());

    check(mgr.getNumTotalProducts() == 10,
          "Constructor loads all 10 products");

    // add
    auto newItem = std::make_shared<Electronics>(11, "Monitor", 400.00, 8, "Electronics", false, 24, "LG");
    mgr.addProduct(newItem);
    check(mgr.getNumTotalProducts() == 11,
          "addProduct increases count to 11");

    // remove
    mgr.removeProduct(11);
    check(mgr.getNumTotalProducts() == 10,
          "removeProduct decreases count back to 10");

    // remove non-existent — should not crash or change count
    mgr.removeProduct(999);
    check(mgr.getNumTotalProducts() == 10,
          "removeProduct on missing ID leaves count unchanged");

    // update
    auto updated = std::make_shared<Electronics>(1, "Laptop Pro", 1500.00, 10, "Electronics", false, 36, "Dell");
    mgr.updateProduct(1, updated);
    auto fetched = mgr.findProductByID(1);
    check(fetched != nullptr && fetched->getProductName() == "Laptop Pro",
          "updateProduct replaces product name correctly");
    check(fetched != nullptr && fetched->getPrice() == 1500.00,
          "updateProduct replaces product price correctly");

    // restock
    int before = mgr.findProductByID(2)->getQuantity();
    mgr.restockProduct(2, 10);
    check(mgr.findProductByID(2)->getQuantity() == before + 10,
          "restockProduct increases quantity by correct amount");

    // restock with zero — should be rejected
    int afterZero = mgr.findProductByID(2)->getQuantity();
    mgr.restockProduct(2, 0);
    check(mgr.findProductByID(2)->getQuantity() == afterZero,
          "restockProduct ignores zero additionalQuantity");

    // restock with negative — should be rejected
    mgr.restockProduct(2, -5);
    check(mgr.findProductByID(2)->getQuantity() == afterZero,
          "restockProduct ignores negative additionalQuantity");

    // getInventory
    auto inv = mgr.getInventory();
    check(inv.size() == 10,
          "getInventory returns vector of correct size");

    return failed == 0;
}

// ─────────────────────────────────────────────
//  Section 2 — InventoryManager: search and sort
// ─────────────────────────────────────────────

static bool testSearchAndSort() {
    section("2. InventoryManager — Search and Sort");

    InventoryManager mgr(makeSampleProducts());

    // searchByCategory
    auto electronics = mgr.searchByCategory("Electronics");
    check(electronics.size() == 5,
          "searchByCategory returns 5 Electronics products");

    auto food = mgr.searchByCategory("Food");
    check(food.size() == 5,
          "searchByCategory returns 5 Food products");

    auto none = mgr.searchByCategory("NonExistent");
    check(none.empty(),
          "searchByCategory returns empty vector for unknown category");

    // findProductByID — found
    auto found = mgr.findProductByID(6);
    check(found != nullptr && found->getProductName() == "Apple",
          "findProductByID returns correct product for valid ID");

    // findProductByID — not found
    auto notFound = mgr.findProductByID(999);
    check(notFound == nullptr,
          "findProductByID returns nullptr for missing ID");

    // getSortedByPrice — ascending order
    auto byPrice = mgr.getSortedByPrice();
    check(!byPrice.empty(), "getSortedByPrice returns non-empty vector");
    bool priceAscending = true;
    for (size_t i = 1; i < byPrice.size(); ++i)
        if (byPrice[i]->getPrice() < byPrice[i-1]->getPrice())
            priceAscending = false;
    check(priceAscending, "getSortedByPrice returns products in ascending price order");

    // getSortedByQuantity — ascending order
    auto byQty = mgr.getSortedByQuantity();
    check(!byQty.empty(), "getSortedByQuantity returns non-empty vector");
    bool qtyAscending = true;
    for (size_t i = 1; i < byQty.size(); ++i)
        if (byQty[i]->getQuantity() < byQty[i-1]->getQuantity())
            qtyAscending = false;
    check(qtyAscending, "getSortedByQuantity returns products in ascending quantity order");

    // getSortedByName — lexicographic ascending
    auto byName = mgr.getSortedByName();
    check(!byName.empty(), "getSortedByName returns non-empty vector");
    bool nameAscending = true;
    for (size_t i = 1; i < byName.size(); ++i)
        if (byName[i]->getProductName() < byName[i-1]->getProductName())
            nameAscending = false;
    check(nameAscending, "getSortedByName returns products in ascending name order");

    return true;
}

// ─────────────────────────────────────────────
//  Section 3 — InventoryManager: single-threaded order processing
// ─────────────────────────────────────────────

static bool testSingleThreadedOrders() {
    section("3. InventoryManager — Single-Threaded Order Processing");

    InventoryManager mgr(makeSampleProducts());

    // successful order
    int qtyBefore = mgr.findProductByID(4)->getQuantity(); // Headphones: 30
    mgr.processOrder(4, 5);
    check(mgr.findProductByID(4)->getQuantity() == qtyBefore - 5,
          "processOrder deducts correct quantity on success");
    check(mgr.getSuccessfulOrderCount() == 1,
          "processOrder increments successfulOrders on success");
    check(mgr.getTotalOrders() == 1,
          "processOrder increments totalOrdersProcessed");

    // insufficient stock — should fail, not go negative
    int qtyTablet = mgr.findProductByID(3)->getQuantity(); // Tablet: 5
    mgr.processOrder(3, 100);
    check(mgr.findProductByID(3)->getQuantity() == qtyTablet,
          "processOrder does not deduct when stock is insufficient");
    check(mgr.getFailedOrderCount() == 1,
          "processOrder increments failedOrders on stock failure");

    // invalid product ID
    int ordersBefore = mgr.getTotalOrders();
    mgr.processOrder(999, 1);
    check(mgr.getTotalOrders() == ordersBefore,
          "processOrder does not increment orders for unknown product ID");

    // zero quantity — should be rejected
    int qtyLaptop = mgr.findProductByID(1)->getQuantity();
    mgr.processOrder(1, 0);
    check(mgr.findProductByID(1)->getQuantity() == qtyLaptop,
          "processOrder rejects zero quantity order");

    // stock never goes negative
    bool noNegativeStock = true;
    for (auto& p : mgr.getInventory())
        if (p->getQuantity() < 0)
            noNegativeStock = false;
    check(noNegativeStock, "Stock quantities remain non-negative after all orders");

    return true;
}

// ─────────────────────────────────────────────
//  Section 4 — InventoryManager: concurrent order simulation
// ─────────────────────────────────────────────

static bool testConcurrentOrders() {
    section("4. InventoryManager — Concurrent Order Simulation");

    InventoryManager mgr(makeSampleProducts());

    int productsBefore = mgr.getNumTotalProducts();

    // Run 5 threads, 10 orders each = 50 concurrent orders
    mgr.simulateConcurrentOrders(5, 10);

    // Product count must be unchanged — orders reduce quantity, not product entries
    check(mgr.getNumTotalProducts() == productsBefore,
          "simulateConcurrentOrders does not remove products from inventory");

    // Total orders processed must equal 5 * 10 = 50
    // (some may fail due to insufficient stock, but all must be recorded)
    check(mgr.getTotalOrders() == 50,
          "simulateConcurrentOrders records all 50 orders");

    // Successful + failed must sum to total
    check(mgr.getSuccessfulOrderCount() + mgr.getFailedOrderCount() == mgr.getTotalOrders(),
          "Successful + failed order counts sum to total");

    // No product quantity is negative
    bool noNegative = true;
    for (auto& p : mgr.getInventory())
        if (p->getQuantity() < 0)
            noNegative = false;
    check(noNegative, "No product quantity is negative after concurrent simulation");

    // Revenue must be non-negative
    check(mgr.getTotalRevenue() >= 0.0,
          "Total revenue is non-negative after concurrent simulation");

    // Success rate is a valid percentage
    double rate = mgr.getSuccessRate();
    check(rate >= 0.0 && rate <= 100.0,
          "Success rate is within valid range [0, 100]");

    // Run again with more threads to stress-test
    InventoryManager mgr2(makeSampleProducts());
    mgr2.simulateConcurrentOrders(10, 20);  // 200 total orders

    bool noNeg2 = true;
    for (auto& p : mgr2.getInventory())
        if (p->getQuantity() < 0)
            noNeg2 = false;
    check(noNeg2,
          "No negative stock after high-load concurrent simulation (10 threads, 20 orders each)");
    check(mgr2.getTotalOrders() == 200,
          "All 200 orders recorded in high-load simulation");

    return true;
}

// ─────────────────────────────────────────────
//  Section 5 — Warehouse: product management
// ─────────────────────────────────────────────

static bool testWarehouseProductManagement() {
    section("5. Warehouse — Product Management");

    Warehouse wh("WH-E1", "Electronics Hub", "Durban", WarehouseType::ELECTRONICS, 50);

    auto laptop   = std::make_shared<Electronics>(1, "Laptop",    1200.00, 10, "Electronics", false, 24, "Dell");
    auto phone    = std::make_shared<Electronics>(2, "Phone",      800.00, 20, "Electronics", false, 12, "Samsung");
    auto apple    = std::make_shared<Food>(3, "Apple", 0.50, 100, "Food", false, "2026-12-31", 0.0);

    // addProduct — correct type
    check(wh.addProduct(laptop), "addProduct accepts Electronics product in Electronics warehouse");
    check(wh.addProduct(phone),  "addProduct accepts second Electronics product");

    // addProduct — wrong type
    check(!wh.addProduct(apple), "addProduct rejects Food product in Electronics warehouse");

    // hasProduct
    check(wh.hasProduct(1),   "hasProduct returns true for existing product");
    check(!wh.hasProduct(99), "hasProduct returns false for non-existent product");

    // getProduct
    auto fetched = wh.getProduct(1);
    check(fetched != nullptr && fetched->getProductName() == "Laptop",
          "getProduct returns correct product");
    check(wh.getProduct(99) == nullptr,
          "getProduct returns nullptr for missing ID");

    // getTotalProducts
    check(wh.getTotalProducts() == 2,
          "getTotalProducts returns correct count after additions");

    // listAllProducts
    auto all = wh.listAllProducts();
    check(all.size() == 2, "listAllProducts returns vector of correct size");

    // removeProduct
    check(wh.removeProduct(2), "removeProduct returns true for existing product");
    check(!wh.hasProduct(2),   "Product is no longer found after removeProduct");
    check(wh.getTotalProducts() == 1,
          "getTotalProducts decrements after removeProduct");

    // removeProduct — non-existent
    check(!wh.removeProduct(99),
          "removeProduct returns false for non-existent product");

    // isFull — capacity check
    Warehouse small("WH-S", "Small", "Test", WarehouseType::GENERAL, 2);
    auto p1 = std::make_shared<Electronics>(10, "Item1", 10.0, 1, "Electronics", false, 1, "X");
    auto p2 = std::make_shared<Electronics>(11, "Item2", 10.0, 1, "Electronics", false, 1, "X");
    auto p3 = std::make_shared<Electronics>(12, "Item3", 10.0, 1, "Electronics", false, 1, "X");
    small.addProduct(p1);
    small.addProduct(p2);
    check(small.isFull(), "isFull returns true when capacity is reached");
    check(!small.addProduct(p3), "addProduct rejects new item when warehouse is full");

    return true;
}

// ─────────────────────────────────────────────
//  Section 6 — Warehouse: order processing and statistics
// ─────────────────────────────────────────────

static bool testWarehouseOrders() {
    section("6. Warehouse — Order Processing and Statistics");

    Warehouse wh("WH-F1", "Food Store", "Durban", WarehouseType::FOOD, 50);
    auto milk   = std::make_shared<Food>(1, "Milk",  1.20, 20, "Food", false, "2026-06-01", 0.1);
    auto bread  = std::make_shared<Food>(2, "Bread", 2.00, 10, "Food", false, "2026-04-10", 0.0);
    wh.addProduct(milk);
    wh.addProduct(bread);

    // successful order
    int milkBefore = wh.getProduct(1)->getQuantity();
    check(wh.processOrder(1, 5), "processOrder returns true on valid order");
    check(wh.getProduct(1)->getQuantity() == milkBefore - 5,
          "processOrder correctly deducts quantity from product");
    check(wh.getSuccessfulOrders() == 1,
          "Successful order count increments correctly");
    check(wh.getTotalOrders() == 1,
          "Total order count increments correctly");

    // insufficient stock
    check(!wh.processOrder(2, 100),
          "processOrder returns false when stock is insufficient");
    check(wh.getProduct(2)->getQuantity() == 10,
          "Quantity unchanged after failed order");
    check(wh.getFailedOrders() == 1,
          "Failed order count increments correctly");

    // non-existent product
    check(!wh.processOrder(99, 1),
          "processOrder returns false for non-existent product");

    // statistics integrity
    check(wh.getTotalOrders() == wh.getSuccessfulOrders() + wh.getFailedOrders(),
          "Total orders equals sum of successful and failed orders");

    // success rate
    double rate = wh.getSuccessRate();
    check(rate >= 0.0 && rate <= 100.0,
          "getSuccessRate returns value in valid range [0, 100]");

    // total value — must be positive since we have stock
    check(wh.getTotalValue() > 0.0,
          "getTotalValue returns positive value with products in stock");

    // revenue — must be positive after a successful order
    check(wh.getTotalRevenue() > 0.0,
          "getTotalRevenue is positive after a successful order");

    return true;
}

// ─────────────────────────────────────────────
//  Section 7 — WarehouseNetwork: routing and lookup
// ─────────────────────────────────────────────

static bool testWarehouseNetwork() {
    section("7. WarehouseNetwork — Routing and Lookup");

    WarehouseNetwork network;

    auto whElec = std::make_shared<Warehouse>("WH-E1", "Electronics Hub", "Durban",    WarehouseType::ELECTRONICS, 50);
    auto whFood = std::make_shared<Warehouse>("WH-F1", "Food Store",      "Cape Town", WarehouseType::FOOD,        50);
    auto whGen  = std::make_shared<Warehouse>("WH-G1", "General Store",   "Joburg",    WarehouseType::GENERAL,     50);

    auto laptop = std::make_shared<Electronics>(1, "Laptop",  1200.00, 10, "Electronics", false, 24, "Dell");
    auto phone  = std::make_shared<Electronics>(2, "Phone",    800.00, 20, "Electronics", false, 12, "Samsung");
    auto milk   = std::make_shared<Food>(3, "Milk",   1.20, 30, "Food", false, "2026-06-01", 0.1);
    auto bread  = std::make_shared<Food>(4, "Bread",  2.00, 15, "Food", false, "2026-04-10", 0.0);

    whElec->addProduct(laptop);
    whElec->addProduct(phone);
    whFood->addProduct(milk);
    whFood->addProduct(bread);

    network.addWarehouse(whElec);
    network.addWarehouse(whFood);
    network.addWarehouse(whGen);

    // warehouse count
    check(network.getTotalWarehouses() == 3,
          "getTotalWarehouses returns correct count after addWarehouse");

    // getWarehouse — found
    auto fetched = network.getWarehouse("WH-E1");
    check(fetched != nullptr && fetched->getID() == "WH-E1",
          "getWarehouse returns correct warehouse by ID");

    // getWarehouse — not found
    check(network.getWarehouse("WH-MISSING") == nullptr,
          "getWarehouse returns nullptr for unknown ID");

    // getAllWarehouses
    check(network.getAllWarehouses().size() == 3,
          "getAllWarehouses returns all three warehouses");

    // findProduct — exists
    auto foundLaptop = network.findProduct(1);
    check(foundLaptop != nullptr && foundLaptop->getProductName() == "Laptop",
          "findProduct locates product across the network");

    // findProduct — does not exist
    check(network.findProduct(999) == nullptr,
          "findProduct returns nullptr for missing product ID");

    // findWarehouseWithProduct
    auto hostWarehouse = network.findWarehouseWithProduct(3);
    check(hostWarehouse != nullptr && hostWarehouse->getID() == "WH-F1",
          "findWarehouseWithProduct returns the correct warehouse");
    check(network.findWarehouseWithProduct(999) == nullptr,
          "findWarehouseWithProduct returns nullptr for missing product");

    // getAllProducts
    auto allProducts = network.getAllProducts();
    check(allProducts.size() == 4,
          "getAllProducts aggregates products across all warehouses");

    // processOrder — routes to correct warehouse
    int laptopBefore = laptop->getQuantity();
    check(network.processOrder(1, 2),
          "WarehouseNetwork::processOrder succeeds for valid order");
    check(laptop->getQuantity() == laptopBefore - 2,
          "WarehouseNetwork::processOrder deducts from correct warehouse product");

    // processOrder — insufficient stock
    check(!network.processOrder(4, 1000),
          "WarehouseNetwork::processOrder returns false on insufficient stock");

    // processOrder — product not in any warehouse
    check(!network.processOrder(999, 1),
          "WarehouseNetwork::processOrder returns false for unknown product ID");

    // system statistics
    check(network.getTotalProducts() > 0,
          "getTotalProducts returns positive count across network");
    check(network.getTotalSystemValue() > 0.0,
          "getTotalSystemValue returns positive value");
    check(network.getTotalSystemRevenue() >= 0.0,
          "getTotalSystemRevenue is non-negative");

    return true;
}

// ─────────────────────────────────────────────
//  Section 8 — Concurrency: no negative stock under parallel warehouse orders
// ─────────────────────────────────────────────

static bool testConcurrentWarehouseOrders() {
    section("8. Concurrency — Parallel Warehouse-Level Orders");

    // Single warehouse, single contested product, many threads.
    // Every thread drains a little stock; total deducted must never exceed initial quantity.
    auto wh = std::make_shared<Warehouse>("WH-C1", "Concurrency Test", "Test", WarehouseType::ELECTRONICS, 10);
    auto chip = std::make_shared<Electronics>(1, "Chip", 10.0, 50, "Electronics", false, 6, "Intel");
    wh->addProduct(chip);

    const int numThreads = 10;
    const int ordersEach = 8;  // 10 * 8 = 80 attempts; only 50 units available

    std::vector<std::thread> threads;
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&wh]() {
            for (int j = 0; j < ordersEach; ++j)
                wh->processOrder(1, 1);
        });
    }
    for (auto& t : threads) t.join();

    int remaining = wh->getProduct(1)->getQuantity();
    check(remaining >= 0,
          "Product quantity is non-negative after parallel warehouse orders");
    check(wh->getSuccessfulOrders() + wh->getFailedOrders() == numThreads * ordersEach,
          "All warehouse order attempts are accounted for");
    check(wh->getSuccessfulOrders() <= 50,
          "Successful warehouse orders do not exceed initial stock of 50");

    return true;
}

// ─────────────────────────────────────────────
//  main
// ─────────────────────────────────────────────

int main() {
    std::cout << "======================================" << std::endl;
    std::cout << "              Phase 2 Tests           " << std::endl;
    std::cout << "======================================" << std::endl;

    testInventoryBasicOps();
    testSearchAndSort();
    testSingleThreadedOrders();
    testConcurrentOrders();
    testWarehouseProductManagement();
    testWarehouseOrders();
    testWarehouseNetwork();
    testConcurrentWarehouseOrders();

    std::cout << "\n======================================" << std::endl;
    std::cout << "  Results: " << passed << " passed, " << failed << " failed" << std::endl;
    std::cout << "======================================" << std::endl;

    return (failed == 0) ? 0 : 1;
}
