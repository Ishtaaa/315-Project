#include "InventoryManager.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <random>

// ─── Constructor 
// Start with some products and copy them into the internal map.
InventoryManager::InventoryManager(std::vector<std::shared_ptr<Product>> products)
    : nextOrderID(1), totalOrdersProcessed(0),
      successfulOrders(0), failedOrders(0), totalRevenue(0.0)
{
    // Store each product by its ID so we can look it up later.
    for (const auto& product : products)
        inventory[product->getProductID()] = product;
}

// ─── Private Helpers 

// Send all log output through this function so that messages from different
// threads do not get mixed together on the console.
void InventoryManager::logMessage(const std::string& message) const {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << message << std::endl;
}

// Update shared statistics for a single order in a thread-safe way.
void InventoryManager::updateStatistics(bool success, double revenue) {
    std::lock_guard<std::mutex> lock(statsMutex);
    totalOrdersProcessed++;
    if (success) {
        successfulOrders++;
        totalRevenue += revenue;
    } else {
        failedOrders++;
    }
}

// Create a new order object, assign it the next ID, and add it to history.
Order InventoryManager::createOrder(int productID, int quantity, std::string status) {
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    Order order(nextOrderID++, productID, quantity);
    order.setOrderStatus(status);
    orderHistory.push_back(order);
    return order;
}

// ─── Worker (runs on each thread) 

// Each worker thread randomly picks products and quantities to simulate
// incoming orders. The mutex makes the stock check and deduction atomic.
void InventoryManager::orderProcessingWorker(int threadID, int numOrders) {
    // Snapshot product IDs before looping — avoids holding the lock per order
    std::vector<int> productIDs;
    {
        // Take a snapshot of all product IDs while holding the lock once.
        std::lock_guard<std::mutex> lock(inventoryMutex);
        for (const auto& entry : inventory)
            productIDs.push_back(entry.first);
    }

    if (productIDs.empty()) {
        logMessage("[Thread " + std::to_string(threadID) + "] No products available.");
        return;
    }

    // Each thread seeds its engine differently to avoid identical order patterns
    // Seed the random generator differently for each thread so they do
    // not all generate the exact same sequence of orders.
    std::mt19937 rng(std::random_device{}() + static_cast<unsigned>(threadID));
    std::uniform_int_distribution<int> productDist(0, static_cast<int>(productIDs.size()) - 1);
    std::uniform_int_distribution<int> qtyDist(1, 3);

    for (int i = 0; i < numOrders; ++i) {
        int productID    = productIDs[productDist(rng)];
        int requestedQty = qtyDist(rng);
        bool success     = false;
        double revenue   = 0.0;

        // Critical section: only one thread can run this block at a time.
        // This stops two threads from both seeing the same quantity and
        // both deducting from it.
        {
            std::lock_guard<std::mutex> lock(inventoryMutex);
            auto it = inventory.find(productID);
            if (it != inventory.end()) {
                int currentQty = it->second->getQuantity();
                if (currentQty >= requestedQty) {
                    it->second->setQuantity(currentQty - requestedQty);
                    revenue = it->second->calculateFinalPrice() * requestedQty;
                    success = true;
                }
            }
        }

        std::string status = success ? "SUCCESS" : "FAILED";

        // Build the log message outside of any locks so we keep lock
        // durations short and let other threads make progress.
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "[Thread " << threadID << "]"
            << " Order for Product ID: " << productID
            << " | Qty: " << requestedQty
            << " | Status: " << status;

        if (success) {
            int updatedQty = 0;
            {
                std::lock_guard<std::mutex> lock(inventoryMutex);
                auto it = inventory.find(productID);
                if (it != inventory.end())
                    updatedQty = it->second->getQuantity();
            }
            oss << " | Remaining Stock: " << updatedQty
                << " | Revenue: $" << revenue;
        }

        logMessage(oss.str());

        // These helpers use their own mutexes, and we call them after
        // leaving the inventory lock so we avoid holding multiple locks.
        createOrder(productID, requestedQty, status);
        updateStatistics(success, revenue);
    }
}

// ─── simulateConcurrentOrders 

// Start multiple worker threads to simulate many orders at once.
void InventoryManager::simulateConcurrentOrders(int numThreads, int ordersPerThread) {
    logMessage("--- Starting concurrent order simulation: "
               + std::to_string(numThreads) + " threads, "
               + std::to_string(ordersPerThread) + " orders each ---");

    // Keep track of all worker threads so we can join them later.
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    for (int i = 1; i <= numThreads; ++i)
        threads.emplace_back(&InventoryManager::orderProcessingWorker, this, i, ordersPerThread);

    // Wait for every worker thread to finish before we continue.
    for (auto& t : threads)
        t.join();

    logMessage("--- All threads completed ---");
    displayStatistics();
}

// ─── Inventory Operations 

void InventoryManager::addProduct(std::shared_ptr<Product> product) {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    inventory[product->getProductID()] = product;
}

void InventoryManager::removeProduct(int productID) {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    inventory.erase(productID);
}

void InventoryManager::updateProduct(int productID, std::shared_ptr<Product> updatedProduct) {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    inventory[productID] = updatedProduct;
}

void InventoryManager::restockProduct(int productID, int additionalQuantity) {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto it = inventory.find(productID);
    if (it != inventory.end())
        it->second->setQuantity(it->second->getQuantity() + additionalQuantity);
}

// Process a single order from outside the worker threads API.
void InventoryManager::processOrder(int productID, int quantity) {
    bool success   = false;
    double revenue = 0.0;

    {
        // Critical section: look up the product and update its quantity.
        std::lock_guard<std::mutex> lock(inventoryMutex);
        auto it = inventory.find(productID);
        if (it == inventory.end()) {
            logMessage("Order failed: Product ID " + std::to_string(productID) + " not found.");
            return;
        }
        if (quantity <= 0) {
            logMessage("Order failed: Quantity must be greater than zero.");
            return;
        }
        int currentQty = it->second->getQuantity();
        if (currentQty < quantity) {
            logMessage("Order failed: Not enough stock for Product ID " + std::to_string(productID));
            createOrder(productID, quantity, "FAILED");
            updateStatistics(false, 0.0);
            return;
        }
        it->second->setQuantity(currentQty - quantity);
        revenue = it->second->calculateFinalPrice() * quantity;
        success = true;
    }

    logMessage("Order processed successfully for Product ID " + std::to_string(productID));
    createOrder(productID, quantity, "SUCCESS");
    updateStatistics(success, revenue);
}

// ─── Search & Query 

// Find a product by ID. We copy pointers into a vector and then use
// std::find_if with a lambda to keep the code simple.
std::shared_ptr<Product> InventoryManager::findProductByID(int productID) const {
    std::lock_guard<std::mutex> lock(inventoryMutex);

    std::vector<std::shared_ptr<Product>> all;
    for (const auto& entry : inventory)
        all.push_back(entry.second);

    auto it = std::find_if(all.begin(), all.end(),
        [productID](const std::shared_ptr<Product>& p) {
            return p->getProductID() == productID;
        });

    return (it != all.end()) ? *it : nullptr;
}

std::vector<std::shared_ptr<Product>> InventoryManager::searchByCategory(const std::string& category) const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::vector<std::shared_ptr<Product>> matches;
    for (const auto& entry : inventory)
        if (entry.second->getCategory() == category)
            matches.push_back(entry.second);
    return matches;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getInventory() const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::vector<std::shared_ptr<Product>> result;
    for (const auto& entry : inventory)
        result.push_back(entry.second);
    return result;
}

// ─── Sorting 

// Helper: create a vector of product pointers from the map so we can call std::sort.
static std::vector<std::shared_ptr<Product>>
toVector(const std::map<int, std::shared_ptr<Product>>& m) {
    std::vector<std::shared_ptr<Product>> v;
    for (const auto& entry : m)
        v.push_back(entry.second);
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getSortedByPrice() const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto v = toVector(inventory);
    std::sort(v.begin(), v.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a->getPrice() < b->getPrice();
        });
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getSortedByQuantity() const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto v = toVector(inventory);
    std::sort(v.begin(), v.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a->getQuantity() < b->getQuantity();
        });
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getSortedByName() const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto v = toVector(inventory);
    std::sort(v.begin(), v.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a->getProductName() < b->getProductName();
        });
    return v;
}

// ─── Display 

// Print a snapshot of the current inventory to the console.
void InventoryManager::displayInventory() const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::cout << "\n===== Inventory =====" << std::endl;
    for (const auto& entry : inventory)
        std::cout << entry.second->getProductInfo() << std::endl;
    std::cout << "=====================" << std::endl;
}

void InventoryManager::displayOrderHistory() const {
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    std::cout << "\n===== Order History =====" << std::endl;
    for (const auto& order : orderHistory)
        order.displayOrder();
    std::cout << "=========================" << std::endl;
}

// Show a summary of how the system has been performing so far.
void InventoryManager::displayStatistics() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    double rate = (totalOrdersProcessed > 0)
                  ? (static_cast<double>(successfulOrders) / totalOrdersProcessed * 100.0)
                  : 0.0;
    oss << "\n===== Statistics =====\n"
        << "Total Products       : " << inventory.size()     << "\n"
        << "Total Orders         : " << totalOrdersProcessed << "\n"
        << "Successful Orders    : " << successfulOrders      << "\n"
        << "Failed Orders        : " << failedOrders          << "\n"
        << "Total Revenue        : $" << totalRevenue         << "\n"
        << "Order Success Rate   : " << rate << "%\n"
        << "======================";
    std::cout << oss.str() << std::endl;
}

// ─── Getters 

int InventoryManager::getNumTotalProducts() const {
    std::lock_guard<std::mutex> lock(inventoryMutex);
    return static_cast<int>(inventory.size());
}
int InventoryManager::getTotalOrders() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    return totalOrdersProcessed;
}
int InventoryManager::getSuccessfulOrderCount() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    return successfulOrders;
}
int InventoryManager::getFailedOrderCount() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    return failedOrders;
}
double InventoryManager::getSuccessRate() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    if (totalOrdersProcessed == 0) return 0.0;
    return static_cast<double>(successfulOrders) / totalOrdersProcessed * 100.0;
}
double InventoryManager::getTotalRevenue() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    return totalRevenue;
}