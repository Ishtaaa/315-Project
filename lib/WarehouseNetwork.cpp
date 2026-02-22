#include "../include/WarehouseNetwork.h"
#include "../include/Product.h"
#include <algorithm>

void WarehouseNetwork::addWarehouse(std::shared_ptr<Warehouse> warehouse) {
    if (!warehouse) return;
    std::lock_guard<std::mutex> lock(networkMutex);
    warehouses.push_back(std::move(warehouse));
}

std::shared_ptr<Warehouse> WarehouseNetwork::getWarehouse(const std::string& id) const {
    std::lock_guard<std::mutex> lock(networkMutex); //mutex ensures thread safety when accessing the warehouses vector
    auto it = std::find_if(warehouses.begin(), warehouses.end(), 
        [&id](const std::shared_ptr<Warehouse>& w) { return w->getID() == id; }); // find_if to search for warehouse with matching ID 
    if (it == warehouses.end()) return nullptr; 
    return *it;
}

std::vector<std::shared_ptr<Warehouse>> WarehouseNetwork::getAllWarehouses() const {
    std::lock_guard<std::mutex> lock(networkMutex); //mutex ensures thread safety when accessing the warehouses vector
    return warehouses;
}

std::shared_ptr<Product> WarehouseNetwork::findProduct(int productID) const {
    std::lock_guard<std::mutex> lock(networkMutex);
    for (const auto& w : warehouses) { 
        auto p = w->getProduct(productID); 
        if (p) return p;
    }
    return nullptr;
}

Warehouse* WarehouseNetwork::findWarehouseWithProduct(int productID) const {
    std::lock_guard<std::mutex> lock(networkMutex);
    for (const auto& w : warehouses) { // reference variable used to avoid unnecessary copying of shared_ptr objects while iterating through the warehouses vector
        if (w->hasProduct(productID)) return w.get();
    }
    return nullptr;
}

std::vector<std::shared_ptr<Product>> WarehouseNetwork::getAllProducts() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    std::vector<std::shared_ptr<Product>> result;
    for (const auto& w : warehouses) {
        auto list = w->listAllProducts();
        for (auto& p : list) result.push_back(std::move(p));
    }
    return result;
}

bool WarehouseNetwork::processOrder(int productID, int quantity) {
    std::shared_ptr<Warehouse> wh;
    {
        std::lock_guard<std::mutex> lock(networkMutex);
        for (const auto& w : warehouses) {
            if (w->hasProduct(productID)) {
                wh = w;
                break;
            }
        }
    }
    if (!wh) return false;
    return wh->processOrder(productID, quantity);
}

int WarehouseNetwork::getTotalProducts() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    int count = 0;
    for (const auto& w : warehouses) count += w->getTotalProducts();
    return count;
}

int WarehouseNetwork::getTotalWarehouses() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    return static_cast<int>(warehouses.size());
}

double WarehouseNetwork::getTotalSystemValue() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    double sum = 0.0;
    for (const auto& w : warehouses) sum += w->getTotalValue();
    return sum;
}

double WarehouseNetwork::getTotalSystemRevenue() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    double sum = 0.0;
    for (const auto& w : warehouses) sum += w->getTotalRevenue();
    return sum;
}

void WarehouseNetwork::displayNetworkStatus() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    for (const auto& w : warehouses)
        std::cout << w->getWarehouseInfo() << "\n";
}

void WarehouseNetwork::displayAllInventories() const {
    std::lock_guard<std::mutex> lock(networkMutex);
    for (const auto& w : warehouses) {
        std::cout << w->getWarehouseInfo() << "\n";
        w->displayInventory();
    }
}
