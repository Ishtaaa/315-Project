#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include "../include/WarehouseNetwork.h"
#include "../include/Order.h"

class InventoryManager {
private:

    std::shared_ptr<WarehouseNetwork> network;
    
    // ===== THREADING & SYNCHRONIZATION (ALL MUTEX-BASED) =====
    mutable std::mutex managerMutex;     // Protects manager-level operations
    mutable std::mutex logMutex;         // Protects console output
    mutable std::mutex orderHistoryMutex; // Protects order history
    mutable std::mutex statsMutex;       // Protects statistics
    
    // order tracking
    std::vector<Order> orderHistory;
    int nextOrderID;  // Protected by managerMutex
    
    //stats
    int totalOrdersProcessed;   // Protected by statsMutex
    int successfulOrders;       // Protected by statsMutex
    int failedOrders;           // Protected by statsMutex
    double totalRevenue;        // Protected by statsMutex
    
    // ===== PRIVATE HELPERS =====
    void logMessage(const std::string& message);
    void updateStatistics(bool success, double revenue);
    Order createOrder(int productID, int quantity);
    
public:
    // ===== CONSTRUCTOR =====
    explicit InventoryManager(std::shared_ptr<WarehouseNetwork> warehouseNetwork);
    
    // ===== SINGLE ORDER PROCESSING (thread-safe with mutex) =====
    bool processOrder(int productID, int quantity);
    bool processOrder(const Order& order);
    
    // ===== MULTI-THREADED ORDER PROCESSING =====
    void simulateConcurrentOrders(int numThreads, int ordersPerThread);
    
    // ===== PRODUCT SEARCH (thread-safe) =====
    std::shared_ptr<Product> findProduct(int productID) const;
    std::vector<std::shared_ptr<Product>> getAllProducts() const;
    std::vector<std::shared_ptr<Product>> searchByCategory(const std::string& category) const;
    std::vector<std::shared_ptr<Product>> searchByWarehouse(const std::string& warehouseID) const;
    
    // ===== SORTING (STL algorithms - required) =====
    std::vector<std::shared_ptr<Product>> sortProductsByPrice() const;
    std::vector<std::shared_ptr<Product>> sortProductsByQuantity() const;
    std::vector<std::shared_ptr<Product>> sortProductsByName() const;
    
    // ===== ORDER HISTORY =====
    std::vector<Order> getOrderHistory() const;
    std::vector<Order> getSuccessfulOrders() const;
    std::vector<Order> getFailedOrders() const;
    
    // ===== STATISTICS (all thread-safe with mutex) =====
    int getTotalOrders() const;
    int getSuccessfulOrderCount() const;
    int getFailedOrderCount() const;
    double getSuccessRate() const;
    double getTotalRevenue() const;
    int getTotalProducts() const;
    int getTotalWarehouses() const;
    
    // ===== DISPLAY =====
    void displayAllProducts() const;
    void displayStatistics() const;
    void displayWarehouseStatus() const;
    void displayOrderHistory() const;
    
    // ===== WAREHOUSE ACCESS =====
    std::shared_ptr<WarehouseNetwork> getNetwork() const { return network; }
    
private:
    // ===== THREAD WORKER FUNCTION =====
    void orderProcessingWorker(int threadID, int numOrders);
};

#endif // INVENTORY_MANAGER_H