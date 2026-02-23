#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include "Product.h"

class InventoryManager {
private:

    
    mutable std::mutex managerMutex;     // Protects manager-level operations
    mutable std::mutex logMutex;         // Protects console output
    mutable std::mutex orderHistoryMutex; // Protects order history
    mutable std::mutex statsMutex;       // Protects statistics
    
    // order tracking
    //std::vector<Orders> orderHistory;
   // int nextOrderID;  // Protected by managerMutex
    
    //stats
    int totalOrdersProcessed;   // Protected by statsMutex
    int successfulOrders;       // Protected by statsMutex
    int failedOrders;           // Protected by statsMutex
    double totalRevenue;        // Protected by statsMutex
    
    // helper functions
    void logMessage(const std::string& message) ;
    void updateStatistics(bool success, double revenue);
    //Orders createOrder(int productID, int quantity); //uses std::lock_guard<std::mutex> lock(managerMutex) to ensure thread safety when creating orders and incrementing order ID
    
public:
    //uses std::move to efficiently initialize the network pointer without unnecessary copying -- memory safe
   // explicit InventoryManager(std::shared_ptr<WarehouseNetwork> warehouseNetwork); // constructor to initialize the network 
    
    // single order processing - thread-safe using mutex
    bool processOrder(int productID, int quantity); //uses createOrder to generate an order and processes it 
   // bool processOrder(const Orders& order); // overloaded version to process an existing order object 
    
    // multi threaded order processing simulation
    void simulateConcurrentOrders(int numThreads, int ordersPerThread); //reserves threads and starts them to process orders concurrently, then joins them in a forloop to ensure completion
    
    // product search and display
    std::shared_ptr<Product> findProduct(int productID) ; //uses if statements to check if network is valid and then calls findProduct on the network, returns nullptr if not found or network is invalid
    std::vector<std::shared_ptr<Product>> getAllProducts() ; //uses if statements to check if network is valid and then calls getAllProducts on the network, returns empty vector if network is invalid
    std::vector<std::shared_ptr<Product>> searchByCategory(const std::string& category) ; //uses product vector
    std::vector<std::shared_ptr<Product>> searchByWarehouse(const std::string& warehouseID) ;
    
    // statistics and reporting
    std::vector<std::shared_ptr<Product>> sortProductsByPrice() ;
    std::vector<std::shared_ptr<Product>> sortProductsByQuantity() ;
    std::vector<std::shared_ptr<Product>> sortProductsByName() ;
    
    // order history
   // std::vector<Orders> getOrderHistory() ;
   // std::vector<Orders> getSuccessfulOrders() ;
   // std::vector<Orders> getFailedOrders() ;
    
    // statistics getters
    int getTotalOrders() ;
    int getSuccessfulOrderCount() ;
    int getFailedOrderCount() ;
    double getSuccessRate() ;
    double getTotalRevenue() ;
    int getTotalProducts() ;
    int getTotalWarehouses() ;
    
    // display functions
    void displayAllProducts() ;
    void displayWarehouseStatus() ;
    void displayOrderHistory() ;
    
    // network access
   // std::shared_ptr<WarehouseNetwork> getNetwork() const { return network; }
    
private:
    // thread worker for simulating concurrent orders - phase 2
    void orderProcessingWorker(int threadID, int numOrders);
};
#endif 