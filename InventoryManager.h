#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include <iostream>
#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include <map>
#include "Product.h"
#include "Order.h"

class InventoryManager
{
private:
    std::map<int, std::shared_ptr<Product>> inventory;
    std::vector<Order> orderHistory;
    mutable std::mutex inventoryMutex;
    mutable std::mutex orderHistoryMutex;
    mutable std::mutex logMutex;
    mutable std::mutex statsMutex;
    int totalOrdersProcessed;
    int successfulOrders;
    int failedOrders;
    double totalRevenue;
    int nextOrderID;
    void orderProcessingWorker(int threadID, int numOrders);
    void logMessage(const std::string &message) const;
    void updateStatistics(bool success, double revenue);
    Order createOrder(int productID, int quantity, std::string status);

public:
    explicit InventoryManager(std::vector<std::shared_ptr<Product>> products);

    //inventory operations
    void addProduct(std::shared_ptr<Product> product);
    void removeProduct(int productID);
    void updateProduct(int productID, std::shared_ptr<Product> updatedProduct);
    void restockProduct(int productID, int additionalQuantity);
    std::vector<std::shared_ptr<Product>> getInventory() const;
    //searching/sorting
    std::vector<std::shared_ptr<Product>> searchByCategory(const std::string &category) const;
    std::vector<std::shared_ptr<Product>> getSortedByPrice() const;
    std::vector<std::shared_ptr<Product>> getSortedByQuantity() const;
    std::vector<std::shared_ptr<Product>> getSortedByName() const;
    std::shared_ptr<Product> findProductByID(int productID) const;

    //multi-threading
    void processOrder(int productID, int quantity);
    void simulateConcurrentOrders(int numThreads, int ordersPerThread);

    //display
    void displayInventory() const;
    void displayOrderHistory() const;
    void displayStatistics() const;
    //getters
    int getTotalOrders() const;
    int getSuccessfulOrderCount() const;
    int getFailedOrderCount() const;
    double getSuccessRate() const;
    double getTotalRevenue() const;
    int getNumTotalProducts() const;
};
#endif
