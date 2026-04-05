#include <memory>
#include <vector>
#include <iostream>
#include "InventoryManager.h"
#include "Electronics.h"
#include "Food.h"

int main() {
    // Create fake products.
    std::vector<std::shared_ptr<Product>> products;
    products.push_back(std::make_shared<Electronics>(
        101, "Smartphone X", 799.99, 25, "Electronics", false, 24, "AcmeTech"));
    products.push_back(std::make_shared<Electronics>(
        102, "Laptop Pro", 1299.50, 10, "Electronics", false, 12, "AcmeTech"));
    products.push_back(std::make_shared<Food>(
        201, "Organic Apples", 3.49, 150, "Grocery", false, "2026-12-31", 0.10));
    products.push_back(std::make_shared<Food>(
        202, "Almond Milk", 2.99, 80, "Grocery", false, "2026-08-15", 0.0));

    // Initialize inventory manager.
    InventoryManager manager(products);

    std::cout << "Initial state:" << std::endl;
    manager.displayInventory();

    // Direct orders (print-only checks; no asserts).
    std::cout << "\nPlacing direct orders..." << std::endl;
    manager.processOrder(101, 2);     // valid
    manager.processOrder(201, 12);    // valid
    manager.processOrder(999, 1);     // invalid product
    manager.processOrder(102, 0);     // invalid quantity

    // Multithreaded simulation.
    std::cout << "\nRunning multithreaded simulation (4 threads x 10 orders)..." << std::endl;
    manager.simulateConcurrentOrders(4, 10);

    // Final reports.
    std::cout << "\nFinal inventory:" << std::endl;
    manager.displayInventory();

    manager.displayOrderHistory();
    manager.displayStatistics();

    return 0;
}

