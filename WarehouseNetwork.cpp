#include "WarehouseNetwork.h"

void WarehouseNetwork::addWarehouse(std::shared_ptr<Warehouse> warehouse) {
    warehouses.push_back(warehouse);
}

std::shared_ptr<Warehouse> WarehouseNetwork::getWarehouse(const std::string& id) const {
    // will be implemented in phase 2
    (void)id;
    return nullptr;
}

std::vector<std::shared_ptr<Warehouse>> WarehouseNetwork::getAllWarehouses() const {
    return warehouses;
}

std::shared_ptr<Product> WarehouseNetwork::findProduct(int productID) const {
    // will be implemented in phase 2
    (void)productID;
    return nullptr;
}

Warehouse* WarehouseNetwork::findWarehouseWithProduct(int productID) const {
    // will be implemented in phase 2
    (void)productID;
    return nullptr;
}

std::vector<std::shared_ptr<Product>> WarehouseNetwork::getAllProducts() const {
    // will be implemented in phase 2
    std::vector<std::shared_ptr<Product>> products;
    return products;
}
