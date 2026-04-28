#ifndef WAREHOUSE_NETWORK_H
#define WAREHOUSE_NETWORK_H

#include <vector>
#include <memory>
#include <mutex>
#include "Warehouse.h"

class WarehouseNetwork {
private:

    std::vector<std::shared_ptr<Warehouse>> warehouses;
    mutable std::mutex networkMutex;  // protects the warehouses vector for phase 2 (thread safety)
    
public:

    //constructor
    WarehouseNetwork() = default;
    
    // warehouse management
    void addWarehouse(std::shared_ptr<Warehouse> warehouse);
    std::shared_ptr<Warehouse> getWarehouse(const std::string& id) const;
    std::vector<std::shared_ptr<Warehouse>> getAllWarehouses() const;
    
    // product search across all warehouses
    std::shared_ptr<Product> findProduct(int productID) const;
    Warehouse* findWarehouseWithProduct(int productID) const; //*?
    std::vector<std::shared_ptr<Product>> getAllProducts() const;

    //order processing
    bool processOrder(int productID , int quantity);

    // Concurrent-safe cross-warehouse stock transfer (10-in / 10-out demo).
    bool transferStock(int productID, const std::string& fromID,
                       const std::string& toID, int quantity);

    //statistics
    int getTotalProducts() const;
    int getTotalWarehouses() const;
    double getTotalSystemValue() const;
    double getTotalSystemRevenue() const;

    void displayNetworkStatus() const;
    void displayAllInventories() const;



};

#endif