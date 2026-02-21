// Phase 1 integration test: InventoryManager + WarehouseNetwork + Warehouse + Products
#include <iostream>
#include <memory>
#include "../include/InventoryManager.h"
#include "../include/WarehouseNetwork.h"
#include "../include/Warehouse.h"
#include "../include/Electronics.h"
#include "../include/Food.h"

int main() {
    std::cout << "=== Phase 1 Integration Test ===\n\n";

    auto network = std::make_shared<WarehouseNetwork>();

    auto whElectronics = std::make_shared<Warehouse>("WH-E1", "Electronics Hub", "Building A",
        WarehouseType::ELECTRONICS, 100);
    auto whFood = std::make_shared<Warehouse>("WH-F1", "Food Storage", "Building B",
        WarehouseType::FOOD, 50);

    network->addWarehouse(whElectronics);
    network->addWarehouse(whFood);

    auto laptop = std::make_shared<Electronics>(1001, "Dell XPS 15", 1299.99, 10,
        "Electronics", true, 24, "Dell");
    auto bananas = std::make_shared<Food>(2001, "Organic Bananas", 3.99, 200,
        "Produce", false, "2025-02-20", 0.10);

    whElectronics->addProduct(laptop);
    whFood->addProduct(bananas);

    InventoryManager manager(network);

    std::cout << "Total products: " << manager.getTotalProducts() << "\n";
    std::cout << "Total warehouses: " << manager.getTotalWarehouses() << "\n\n";

    bool ok1 = manager.processOrder(1001, 2);
    bool ok2 = manager.processOrder(2001, 5);
    bool ok3 = manager.processOrder(9999, 1);  // non-existent product

    std::cout << "Order 1001 x2: " << (ok1 ? "OK" : "FAIL") << "\n";
    std::cout << "Order 2001 x5: " << (ok2 ? "OK" : "FAIL") << "\n";
    std::cout << "Order 9999 x1: " << (ok3 ? "OK" : "FAIL") << " (expected fail)\n\n";

    std::cout << "Total orders: " << manager.getTotalOrders() << "\n";
    std::cout << "Success rate: " << manager.getSuccessRate() * 100 << "%\n";
    std::cout << "Revenue: $" << manager.getTotalRevenue() << "\n\n";

    auto byPrice = manager.sortProductsByPrice();
    std::cout << "Products by price (first): " << (byPrice.empty() ? "none" : byPrice.front()->getProductInfo()) << "\n";

    auto byCategory = manager.searchByCategory("Produce");
    std::cout << "Produce count: " << byCategory.size() << "\n";

    std::cout << "\n=== Phase 1 Integration Test Complete ===\n";
    return 0;
}
