#ifndef WAREHOUSE_H
#define WAREHOUSE_H

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "Product.h"

// Enum for warehouse specialization
enum class WarehouseType {
    ELECTRONICS,
    FOOD,
    GENERAL  // Can hold anything
};

class Warehouse {
private:
    // id and location info
    std::string warehouseID;
    std::string warehouseName;
    std::string location;
    WarehouseType specialization;  //  type of products
    
    // inventory management
    std::map<int, std::shared_ptr<Product>> inventory;  // productID -> Product
    int maxCapacity;
    mutable std::mutex inventoryMutex;  //  Protects inventory map
    
    // stats
    int totalOrders;
    int successfulOrders;
    int failedOrders;
    double totalRevenue;
    mutable std::mutex statsMutex;  // ← Protects statistics
    
    // helper functions
    bool canStoreProduct(std::shared_ptr<Product> product) const;
    void updateStatistics(bool success, double revenue);
    
public:
    // constructor 
    //will use std::move to efficiently initialize string members without unnecessary copying -- memory safe
    Warehouse(std::string id, std::string name, std::string loc, 
              WarehouseType type, int capacity);
    
    // inventory operations
    bool addProduct(std::shared_ptr<Product> product); // will use inventoryMutex to ensure thread safety when changing the inventory map & will check specialization, capacity and whether its present before adding

    bool removeProduct(int productID); // will use inventoryMutex to ensure thread safety when changing the inventory map

    std::shared_ptr<Product> getProduct(int productID) const; // will use inventoryMutex to ensure thread safety when accessing the inventory map

    std::vector<std::shared_ptr<Product>> listAllProducts() const; // will use inventoryMutex to ensure thread safety when accessing the inventory map

    bool hasProduct(int productID) const; // will use inventoryMutex to ensure thread safety when accessing the inventory map
    
    // order processing
    bool processOrder(int productID, int quantity); // will check quantity and update stats accordingly, will use inventoryMutex to ensure thread safety when accessing the inventory map and statsMutex to ensure thread safety when updating statistics
    
    // getters for warehouse info 
    std::string getID() const { return warehouseID; } 
    std::string getName() const { return warehouseName; }
    std::string getLocation() const { return location; }
    WarehouseType getSpecialization() const { return specialization; }
    
    // get stats for warehouse all will use std::lock_guard<std::mutex> lock(statsMutex) to ensure thread safety
    int getTotalProducts() const;
    int getTotalOrders() const;
    int getSuccessfulOrders() const;
    int getFailedOrders() const;
    double getTotalRevenue() const;

    //require extra code for calculation of values returned
    double getTotalValue() const; // uses 
    double getSuccessRate() const;
    int getCurrentCapacity() const;
    bool isFull() const;
    
    // display warehouse info and inventory
    std::string getWarehouseInfo() const;
    void displayInventory() const;
};

// Helper function to convert enum to string -- should use a case statement
std::string warehouseTypeToString(WarehouseType type);

#endif