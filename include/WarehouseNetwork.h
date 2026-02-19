#ifndef WAREHOUSE_NETWORK_H
#define WAREHOUSE_NETWORK_H

#include <vector>
#include <memory>
#include <mutex>
#include "Warehouse.h"

class WarehouseNetwork {
private:
    std::vector<std::shared_ptr<Warehouse>> warehouses;
    std::map<int, std::vector<std::shared_ptr<Warehouse>>> productWarehouseMap;  // productID -> list of warehouses that have it
    
public:
    WarehouseNetwork() = default;
    
    // warehouse management
    void addWarehouse(std::shared_ptr<Warehouse> warehouse);
    std::shared_ptr<Warehouse> getWarehouse(const std::string& id) const;
    std::vector<std::shared_ptr<Warehouse>> getAllWarehouses() const;
    
    // product search across all warehouses
    std::shared_ptr<Product> findProduct(int productID) const;
    Warehouse* findWarehouseWithProduct(int productID) const;
    std::vector<std::shared_ptr<Product>> getAllProducts() const;
    
    // order routing
    bool processOrder(int productID, int quantity);
    
    // statistics
    int getTotalProducts() const;
    int getTotalWarehouses() const;
    double getTotalSystemValue() const;
    double getTotalSystemRevenue() const;
    
    // display
    void displayNetworkStatus() const;
    void displayAllInventories() const;
};

#endif