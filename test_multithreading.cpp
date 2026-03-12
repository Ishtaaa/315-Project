// Simple test program that focuses on the multithreading and statistics
// behaviour of InventoryManager. Style is similar to test_inventory.cpp.

#include <iostream>
#include <vector>
#include <memory>

#include "InventoryManager.h"
#include "Electronics.h"
#include "Food.h"
// ai generated for testing of invrntoryManager class
int main() {
    std::cout << "Running InventoryManager multithreading tests..." << std::endl;

    // Create some products with enough stock so threads have something to use.
    std::shared_ptr<Product> phone = std::make_shared<Electronics>(
        1, "Phone", 500.0, 100, "Electronics", false, 24, "ACME");

    std::shared_ptr<Product> laptop = std::make_shared<Electronics>(
        2, "Laptop", 1000.0, 50, "Electronics", false, 12, "ACME");

    std::shared_ptr<Product> apple = std::make_shared<Food>(
        3, "Apple", 2.0, 200, "Food", false, "2026-12-31", 0.1);

    std::vector<std::shared_ptr<Product>> initialProducts;
    initialProducts.push_back(phone);
    initialProducts.push_back(laptop);
    initialProducts.push_back(apple);

    InventoryManager manager(initialProducts);

    // Basic sanity check on inventory after construction.
    if (manager.getNumTotalProducts() != 3) {
        std::cout << "Test failed: expected 3 products right after construction." << std::endl;
        return 1;
    }

    // Test addProduct and findProductByID with a new item.
    std::shared_ptr<Product> tablet = std::make_shared<Electronics>(
        4, "Tablet", 700.0, 30, "Electronics", false, 18, "ACME");
    manager.addProduct(tablet);

    if (manager.getNumTotalProducts() != 4) {
        std::cout << "Test failed: addProduct did not increase product count." << std::endl;
        return 1;
    }

    std::shared_ptr<Product> foundTablet = manager.findProductByID(4);
    if (!foundTablet || foundTablet->getProductName() != "Tablet") {
        std::cout << "Test failed: findProductByID did not find the tablet." << std::endl;
        return 1;
    }

    // Test searchByCategory with both categories.
    std::vector<std::shared_ptr<Product>> electronicsOnly = manager.searchByCategory("Electronics");
    if (electronicsOnly.size() != 3) {
        std::cout << "Test failed: expected 3 electronics products (phone, laptop, tablet)." << std::endl;
        return 1;
    }

    std::vector<std::shared_ptr<Product>> foodOnly = manager.searchByCategory("Food");
    if (foodOnly.size() != 1) {
        std::cout << "Test failed: expected 1 food product (apple)." << std::endl;
        return 1;
    }

    // Test restockProduct on the tablet.
    int oldTabletQty = tablet->getQuantity();
    manager.restockProduct(4, 10);
    if (tablet->getQuantity() != oldTabletQty + 10) {
        std::cout << "Test failed: restockProduct did not update tablet quantity correctly." << std::endl;
        return 1;
    }

    // Test processOrder failure path: invalid product ID should not change stats.
    int ordersBefore = manager.getTotalOrders();
    manager.processOrder(999, 5); // non-existent product
    if (manager.getTotalOrders() != ordersBefore) {
        std::cout << "Test failed: processOrder for invalid ID should not update statistics." << std::endl;
        return 1;
    }

    // Test processOrder success path for a valid product.
    int phoneQtyBefore = phone->getQuantity();
    manager->InventoryManager::processOrder(1, 5);
    if (phone->getQuantity() != phoneQtyBefore - 5) {
        std::cout << "Test failed: processOrder did not reduce phone quantity correctly." << std::endl;
        return 1;
    }

    // Now test the multithreaded order simulation. We do not check the exact
    // number of orders here, but we do expect the statistics to stay
    // consistent and not go out of range.
    int numThreads = 4;
    int ordersPerThread = 10;

    manager.simulateConcurrentOrders(numThreads, ordersPerThread);

    // Check that successful + failed == total orders.
    int totalOrders = manager.getTotalOrders();
    int successes = manager.getSuccessfulOrderCount();
    int failures = manager.getFailedOrderCount();

    if (successes + failures != totalOrders) {
        std::cout << "Test failed: successes + failures does not equal totalOrders." << std::endl;
        return 1;
    }

    // Success rate should always be between 0 and 100, and revenue non-negative.
    double rate = manager.getSuccessRate();
    if (rate < 0.0 || rate > 100.0) {
        std::cout << "Test failed: success rate was out of range 0..100." << std::endl;
        return 1;
    }

    if (manager.getTotalRevenue() < 0.0) {
        std::cout << "Test failed: total revenue should never be negative." << std::endl;
        return 1;
    }

    // As a final safety check, make sure no product quantity went negative.
    std::vector<std::shared_ptr<Product>> finalInventory = manager.getInventory();
    for (std::size_t i = 0; i < finalInventory.size(); ++i) {
        if (finalInventory[i]->getQuantity() < 0) {
            std::cout << "Test failed: product ID " << finalInventory[i]->getProductID()
                      << " ended up with negative quantity." << std::endl;
            return 1;
        }
    }

    // We do not assert on display functions here; we just call them to make sure
    // they do not crash when inventory and history are non-empty.
    manager.displayInventory();
    manager.displayOrderHistory();
    manager.displayStatistics();

    std::cout << "All multithreading tests passed." << std::endl;
    return 0;
}

