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

    std::map<int, std::shared_ptr<Product>> inventory; // productID -> Product
    int maxCapacity;
    bool canStoreProduct(std::shared_ptr<Product> product) const;

     Warehouse(std::string id, std::string name, std::string loc,
              WarehouseType type, int capacity);

    // inventory operations
    std::vector<std::shared_ptr<Product>> listAllProducts() const; // will use inventoryMutex to ensure thread safety when accessing the inventory map

    bool hasProduct(int productID) const; // will use inventoryMutex to ensure thread safety when accessing the inventory map

    // getters for warehouse info
    std::string getID() const { return warehouseID; }
    std::string getName() const { return warehouseName; }
    std::string getLocation() const { return location; }
    WarehouseType getSpecialization() const { return specialization; }

    std::string getWarehouseInfo() const;
    void displayInventory() const;

};
#endif