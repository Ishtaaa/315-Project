#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include <iostream>
#include <mutex>
#include <vector>
#include <thread>
#include <map>
#include "Product.h"
#include "WarehouseNetwork.h"

class InventoryManager
{
private:
    std::shared_ptr<WarehouseNetwork> network;
    mutable std::mutex managerMutex; // mutex implementation will be done in phase 2 for thread safety when accessing or modifying inventory
    // void orderProcessingWorker(int threadID, int numOrders);
    // int totalOrdersProcessed;
    // int successfulOrders;
    // int failedOrders;
    // double totalRevenue;
    int nextOrderID;

public:
    explicit InventoryManager(std::vector<std::shared_ptr<Product>> products); // constructor -- explicit so that it does not automatically convert from vector to InventoryManager
    void addProduct(std::shared_ptr<Product> product);
    void removeProduct(int productID);                                                        // removes a product from inventory by its ID
    void updateProduct(int productID, std::shared_ptr<Product> updatedProduct);               // updates a product's details in inventory by its ID
    void restockProduct(int productID, int additionalQuantity);                               // increases the quantity of a product in inventory by its ID
    std::vector<std::shared_ptr<Product>> getInventory() const;                               // const gives us read only access -- for viewing inventory from menu
    std::vector<std::shared_ptr<Product>> searchByCategory(const std::string category) const; // uses product vector
    // std::vector<std::shared_ptr<Product>> searchByWarehouse(const std::string warehouseID) const;
    void processOrder(int productID, int quantity); // processes an order for a given product ID and quantity, ensuring thread safety when accessing shared resources
    void displayInventory() const;
    void printMessage(const std::string message);

    // int getTotalOrders() const;
    // int getSuccessfulOrderCount() const;
    // int getFailedOrderCount() const;
    // double getSuccessRate() const;
    // double getTotalRevenue() const;
    int getNumTotalProducts() const;

    // void displayOrderHistory() const; // will be implemented in phase 2
    // bool processOrder(Order order);
    // void simulateOrders(int numOrders, int numThreads);
};
#endif