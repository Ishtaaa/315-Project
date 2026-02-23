// Minimal test: WarehouseNetwork + Warehouse + processOrder
#include <iostream>
#include <memory>
#include "../include/WarehouseNetwork.h"
#include "../include/Warehouse.h"
#include "../include/Electronics.h"
#include "../include/Food.h"

int main() {
    std::cout << "Phase 1 minimal test\n";
    auto network = std::make_shared<WarehouseNetwork>();
    auto wh = std::make_shared<Warehouse>("W1", "Main", "Loc", WarehouseType::ELECTRONICS, 10);
    network->addWarehouse(wh);
    auto prod = std::make_shared<Electronics>(1, "Laptop", 999.0, 5, "Electronics", true, 12, "Dell");
    wh->addProduct(prod);
    std::cout << "Products: " << network->getTotalProducts() << "\n";
    bool ok = network->processOrder(1, 2);
    std::cout << "Order: " << (ok ? "OK" : "FAIL") << "\nDone.\n";
    return 0;
}
