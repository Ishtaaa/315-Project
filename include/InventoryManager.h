#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include "Product.h"
#include "WarehouseNetwork.h"
#include "Orders.h"

class InventoryManager {
private:

    std::shared_ptr<WarehouseNetwork> network;
    
    mutable std::mutex managerMutex;     // Protects manager-level operations
    mutable std::mutex logMutex;         // Protects console output
    mutable std::mutex orderHistoryMutex; // Protects order history
    mutable std::mutex statsMutex;       // Protects statistics
    
    // order tracking
    std::vector<Orders> orderHistory;
    int nextOrderID;  // Protected by managerMutex
    
    //stats
    int totalOrdersProcessed;   // Protected by statsMutex
    int successfulOrders;       // Protected by statsMutex
    int failedOrders;           // Protected by statsMutex
    double totalRevenue;        // Protected by statsMutex
    
    // helper functions
    void logMessage(const std::string& message) const;
    void updateStatistics(bool success, double revenue);
    Orders createOrder(int productID, int quantity); //uses std::lock_guard<std::mutex> lock(managerMutex) to ensure thread safety when creating orders and incrementing order ID
    
public:
    //uses std::move to efficiently initialize the network pointer without unnecessary copying -- memory safe
    explicit InventoryManager(std::shared_ptr<WarehouseNetwork> warehouseNetwork); // constructor to initialize the network 
    
    // single order processing - thread-safe using mutex
    bool processOrder(int productID, int quantity); //uses createOrder to generate an order and processes it 
    bool processOrder(const Orders& order); // overloaded version to process an existing order object 
    
    // multi threaded order processing simulation
    void simulateConcurrentOrders(int numThreads, int ordersPerThread); //reserves threads and starts them to process orders concurrently, then joins them in a forloop to ensure completion
    
    // product search and display
    std::shared_ptr<Product> findProduct(int productID) const; //uses if statements to check if network is valid and then calls findProduct on the network, returns nullptr if not found or network is invalid
    std::vector<std::shared_ptr<Product>> getAllProducts() const; //uses if statements to check if network is valid and then calls getAllProducts on the network, returns empty vector if network is invalid
    std::vector<std::shared_ptr<Product>> searchByCategory(const std::string& category) const; //uses product vector
    std::vector<std::shared_ptr<Product>> searchByWarehouse(const std::string& warehouseID) const;
    
    // statistics and reporting
    std::vector<std::shared_ptr<Product>> sortProductsByPrice() const;
    std::vector<std::shared_ptr<Product>> sortProductsByQuantity() const;
    std::vector<std::shared_ptr<Product>> sortProductsByName() const;
    
    // order history
    std::vector<Orders> getOrderHistory() const;
    std::vector<Orders> getSuccessfulOrders() const;
    std::vector<Orders> getFailedOrders() const;
    
    // statistics getters
    int getTotalOrders() const;
    int getSuccessfulOrderCount() const;
    int getFailedOrderCount() const;
    double getSuccessRate() const;
    double getTotalRevenue() const;
    int getTotalProducts() const;
    int getTotalWarehouses() const;
    
    // display functions
    void displayAllProducts() const;
    void displayWarehouseStatus() const;
    void displayOrderHistory() const;
    
    // network access
    std::shared_ptr<WarehouseNetwork> getNetwork() const { return network; }
    
private:
    // thread worker for simulating concurrent orders - phase 2
    void orderProcessingWorker(int threadID, int numOrders);
};
#endif 