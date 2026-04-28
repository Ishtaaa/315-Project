#ifndef WAREHOUSE_H
#define WAREHOUSE_H

#include <string>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include "Product.h"

enum class WarehouseType
{
    ELECTRONICS,
    FOOD,
    GENERAL 
};

class Warehouse {
    private:
    // id and location info
    std::string warehouseID;
    std::string warehouseName;
    std::string location;
    WarehouseType specialization; //  type of products

    //inventory
    std::map<int, std::shared_ptr<Product>> inventory; // productID -> Product
    int maxCapacity;

    //statistics
    int totalOrders = 0;
    int successfulOrders = 0;
    int failedOrders = 0;
    double totalRevenue = 0;

    //void bool success();
    //double revenue();

    //mutex
    mutable std::mutex inventoryMutex;
    mutable std::mutex statsMutex;

    bool canStoreProduct(std::shared_ptr<Product> product) const;

  public:   
    Warehouse(std::string id, std::string name, std::string loc,
              WarehouseType type, int capacity);

    // inventory operations
    std::vector<std::shared_ptr<Product>> listAllProducts() const; // will use inventoryMutex to ensure thread safety when accessing the inventory map
    
    bool isFull();

    //product management
    bool hasProduct(int productID) const; // will use inventoryMutex to ensure thread safety when accessing the inventory map
    bool addProduct(std::shared_ptr<Product> product);
    bool removeProduct(int productID);
    std::shared_ptr<Product>getProduct(int productID);
    //getProduct


    //order processing
    bool processOrder(int productID,int quantity);

    // Atomically transfer quantity units of productID to dest.
    // Uses std::scoped_lock to acquire both warehouse mutexes simultaneously,
    // preventing deadlock even when two threads transfer in opposite directions.
    bool transferStock(int productID, Warehouse* dest, int quantity);

    // getters for warehouse info
    std::string getID() const { return warehouseID; }
    std::string getName() const { return warehouseName; }
    std::string getLocation() const { return location; }
    WarehouseType getSpecialization() const { return specialization; }
    
    int getTotalProducts();

    std::string getWarehouseInfo() const;

    //statistics
    int getTotalOrders()const;
    int getSuccessfulOrders() const;
    int getFailedOrders() const;
    double getTotalRevenue()const;
    double getSuccessRate()const;
    double getTotalValue() const;
    // getCurrentCapacity() const;

    //display
    
    void displayInventory() ;
    void displayWarehouseInfo() ;

};
#endif