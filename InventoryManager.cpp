#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <random>
#include "InventoryManager.h"
#include <chrono>

//  Constructor
// Start with some products and copy them into the internal map.
InventoryManager::InventoryManager(std::vector<std::shared_ptr<Product>> products)
    : totalOrdersProcessed(0),
      successfulOrders(0), failedOrders(0), totalRevenue(0.0),
      nextOrderID(1)
{
    // Store each product by its ID so we can look it up later.
    for (const auto& product : products)
        inventory[product->getProductID()] = product; // will be declared from warehouse network
}

//  Private Helpers

// Send all log output through this function so that messages from different
// threads do not get mixed together on the console.
//uses RAII pattern to ensure the mutex is unlocked when the function returns
void InventoryManager::logMessage(const std::string& message) const
{
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << message << std::endl;
}

// Update shared statistics for a single order in a thread-safe way.
void InventoryManager::updateStatistics(bool success, double revenue)
{
    std::lock_guard<std::mutex> lock(statsMutex);
    totalOrdersProcessed++; // increments the total number of orders processed
    if (success)
    {
        successfulOrders++; ///increases stat if successful
        totalRevenue += revenue;
    }
    else
    {
        failedOrders++; //increases stat if failed
    }
}

// Create a new order object, assign it the next ID, and add it to history.
Order InventoryManager::createOrder(int productID, int quantity, std::string status)
{
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    Order order(nextOrderID++, productID, quantity); // creates a new order
    order.setOrderStatus(status); // sets the order status
    orderHistory.push_back(order);
    return order; // returns the order
}

// Worker (runs each thread)

// Each worker thread randomly picks products and quantities to simulate incoming orders
// Plan: keep logic readable; let processOrder do the locking/validation to avoid double-deduct

void InventoryManager::orderProcessingWorker(int threadID, int numOrders)
{
    int max_qty = 10; //setting a max quantity to 10
    std::random_device rd;  // random device
    std::mt19937 gen(rd()); // random number generator
    std::uniform_int_distribution<int> qtyDist(1, max_qty); // quantity range [1..n]

    for (int i=0; i<numOrders; i++)
    {
        int productID;
        int quantity;

        {
            std::lock_guard<std::mutex> lock(inventoryMutex); //lock inventory mutex to ensure thread safety when accessing inventory
            if (inventory.empty())
            {
                return; //exit if inventory is empty
            }
            std::uniform_int_distribution<int> indexDist(0, inventory.size() - 1); //generates random ints between 0 and inventorySize-1


            auto it = inventory.begin() ; // iterate at begining of inventory
            std::advance(it, indexDist(gen)); //move iterator by random index
            productID = it->first; //set productID to  key of selected product
        }

        quantity = qtyDist(gen);

        logMessage("Thread " + std::to_string(threadID) + " ordering product " +
                   std::to_string(productID) + " of quantity " + std::to_string(quantity));

        // Delegate processing to the single-thread-safe path (prevents double stock updates).
        processOrder(productID, quantity);

        std::this_thread::sleep_for(std::chrono::milliseconds(1000)); //small delay for real world and display purposes
    }

}

//  simulateConcurrentOrders  --required for phase 2

// Start multiple worker threads to simulate many orders at once.
void InventoryManager::simulateConcurrentOrders(int numThreads, int ordersPerThread)
{
    logMessage("Simulating " + std::to_string(numThreads) + " threads with " + std::to_string(ordersPerThread) + " orders per thread.");

    //creates a vector of threads
    std::vector<std::thread> threads;
    // creates a worker for each thread
    for (int i = 0; i < numThreads; ++i)
    {
        //used emplace_back to create a new thread and add it to the vector
        threads.emplace_back(&InventoryManager::orderProcessingWorker, this, i, ordersPerThread);
    }
    // joins all the threads
    for (auto& thread : threads)
    {
        thread.join(); // waits for the thread to finish
    }
    logMessage("All threads completed."); // logs a message when all threads are completed
}

//  Inventory Operations

void InventoryManager::addProduct(std::shared_ptr<Product> product)
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    inventory[product->getProductID()] = product;
}

void InventoryManager::removeProduct(int productID)
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto it = inventory.find(productID);
    if (it == inventory.end())
    {
        logMessage("removeProduct: product " + std::to_string(productID) + " not found");
        return;
    }
    inventory.erase(it);
}



void InventoryManager::updateProduct(int productID, std::shared_ptr<Product> updatedProduct)
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    inventory[productID] = updatedProduct; //update product in inventory
}

void InventoryManager::restockProduct(int productID, int additionalQuantity)
{
    if (additionalQuantity <= 0)
        return;
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto it = inventory.find(productID);
    if (it != inventory.end())
        it->second->setQuantity(it->second->getQuantity() + additionalQuantity);
    else
        logMessage("restockProduct: product " + std::to_string(productID) + " not found"); //log message if product not found
}
enum class Outcome {
//helps us sort the possible outcomes of processing an order 
    Success,
    NotFound,
    BadQty,
    NoStock
};

void InventoryManager::processOrder(int productID, int quantity) {
    Outcome outcome = Outcome::Success; // assume success initially
    double revenue = 0.0;
    int newQuantity = 0;

    {
        std::lock_guard<std::mutex> lock(inventoryMutex);
        auto it = inventory.find(productID);

        // Determine outcome based on checks (product found, quantity valid, stock available)
        if (it == inventory.end()) {
            outcome = Outcome::NotFound;
        } else if (quantity <= 0) {
            outcome = Outcome::BadQty;
        } else {
            int currentQty = it->second->getQuantity();
            if (currentQty < quantity) {
                outcome = Outcome::NoStock;
            } else {
                // Success: update stock and calculate revenue 
                newQuantity = currentQty - quantity;
                it->second->setQuantity(newQuantity);
                revenue = it->second->calculateFinalPrice() * quantity;
                outcome = Outcome::Success;
            }
        }
    } // lock released here

    // Switch on outcome to log, create order, and update statistics
    switch (outcome) {
        case Outcome::NotFound:
            logMessage("Order failed: Product ID " + std::to_string(productID) + " not found.");
            createOrder(productID, quantity, "FAILED");
            updateStatistics(false, 0.0);
            break;

        case Outcome::BadQty:
            logMessage("Order failed: Quantity must be greater than zero.");
            createOrder(productID, quantity, "FAILED");
            updateStatistics(false, 0.0);
            break;

        case Outcome::NoStock:
            logMessage("Order failed: Not enough stock for Product ID " + std::to_string(productID));
            createOrder(productID, quantity, "FAILED");
            updateStatistics(false, 0.0);
            break;

        case Outcome::Success:
            logMessage("Order processed successfully for Product ID " + std::to_string(productID));
            createOrder(productID, quantity, "SUCCESS");
            updateStatistics(true, revenue);
            break;
    }
}



/*
switch(outcome) {
    case Outcome::FailNotFound: //if product not found, log message and create order with FAILED status
        logMessage("Order failed: Product ID " + std::to_string(productID) + " not found.");
        createOrder(productID, quantity, "FAILED");
        updateStatistics(false, 0.0);
        return;
    case Outcome::FailBadQty: //if quantity is less than 1, log message and create order with FAILED status
        logMessage("Order failed: Quantity must be greater than zero.");
        createOrder(productID, quantity, "FAILED");
        updateStatistics(false, 0.0);
        return;
    case Outcome::FailStock: //if quantity is greater than stock, log message and create order with FAILED status
        logMessage("Order failed: Not enough stock for Product ID " + std::to_string(productID));
        createOrder(productID, quantity, "FAILED");
        updateStatistics(false, 0.0);
        return;
    case Outcome::Success: //if quantity is less than stock, log message and create order with SUCCESS status
        logMessage("Order processed successfully for Product ID " + std::to_string(productID));
        createOrder(productID, quantity, "SUCCESS");
        updateStatistics(true, revenue); //update statistics with success and revenue
        return;
    }
*/



//  Search & Query

// Functor used as a predicate for std::find_if when searching by product ID.
struct MatchProductByID
{
    int id;

    bool operator()(const std::shared_ptr<Product>& p) const
    {
        return p->getProductID() == id;
    }
};

// Find a product by ID. We copy pointers into a vector and then use
// std::find_if with a small functor to keep the code readable.
std::shared_ptr<Product> InventoryManager::findProductByID(int productID) const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    std::vector<std::shared_ptr<Product>> all;
    for (const auto& entry : inventory)
        all.push_back(entry.second);

    auto it = std::find_if(all.begin(), all.end(), MatchProductByID{productID});

    return (it != all.end()) ? *it : nullptr;
}

std::vector<std::shared_ptr<Product>> InventoryManager::searchByCategory(const std::string& category) const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::vector<std::shared_ptr<Product>> matches;
    for (const auto& entry : inventory)
        if (entry.second->getCategory() == category)
            matches.push_back(entry.second);
    return matches;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getInventory() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::vector<std::shared_ptr<Product>> result;
    for (const auto& entry : inventory)
        result.push_back(entry.second);
    return result;
}

// Sorting


// Helper- create a vector of product pointers from the map so we can call std::sort.
static std::vector<std::shared_ptr<Product>>
        toVector(const std::map<int, std::shared_ptr<Product>>& m)
{
    std::vector<std::shared_ptr<Product>> v;
    for (const auto& entry : m)
        v.push_back(entry.second);
    return v;
}

// structs used as comparators for std::sort. They keep the sort criteria in one place and make the call sites easier to read.
struct CompareByPrice
{
    bool operator()(const std::shared_ptr<Product>& a,
                    const std::shared_ptr<Product>& b) const
    {
        // Use strict <, not <=, so the ordering stays consistent.
        return a->getPrice() < b->getPrice();
    }
};

struct CompareByQuantity
{
    bool operator()(const std::shared_ptr<Product>& a,
                    const std::shared_ptr<Product>& b) const
    {
        return a->getQuantity() < b->getQuantity();
    }
};

struct CompareByName
{
    bool operator()(const std::shared_ptr<Product>& a,
                    const std::shared_ptr<Product>& b) const
    {
        return a->getProductName() < b->getProductName();
    }
};

std::vector<std::shared_ptr<Product>> InventoryManager::getSortedByPrice() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto v = toVector(inventory);
    std::sort(v.begin(), v.end(), CompareByPrice{});
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getSortedByQuantity() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto v = toVector(inventory);
    std::sort(v.begin(), v.end(), CompareByQuantity{});
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getSortedByName() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    auto v = toVector(inventory);
    std::sort(v.begin(), v.end(), CompareByName{});
    return v;
}

//  Display

// Print a snapshot of the current inventory to the console.
void InventoryManager::displayInventory() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    std::cout << "\n===== Inventory =====" << std::endl;
    for (const auto& entry : inventory)
        std::cout << entry.second->getProductInfo() << std::endl;
    std::cout << "=====================" << std::endl;
}

void InventoryManager::displayOrderHistory() const
{
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    std::cout << "\n===== Order History =====" << std::endl;
    for (const auto& order : orderHistory)
        order.displayOrder();
    std::cout << "=========================" << std::endl;
}

// Show a summary of how the system has been performing so far.
void InventoryManager::displayStatistics() const
{
    std::ostringstream oss; //create string stream to format output
    oss << std::fixed << std::setprecision(2);
    double rate = 0.0;
    int invSize = 0;
    int totOrd = 0;
    int succ = 0;
    int fail = 0;
    double rev = 0.0;
    {
        std::scoped_lock lock(statsMutex, inventoryMutex);
        invSize = static_cast<int>(inventory.size());
        totOrd = totalOrdersProcessed;
        succ = successfulOrders;
        fail = failedOrders;
        rev = totalRevenue;
        rate = (totalOrdersProcessed > 0)
               ? (static_cast<double>(successfulOrders) / totalOrdersProcessed * 100.0)
               : 0.0;
    }
    oss << "\n===== Statistics: ====\n"
        << "Total Products       : " << invSize     << "\n"
        << "Total Orders         : " << totOrd << "\n"
        << "Successful Orders    : " << succ      << "\n"
        << "Failed Orders        : " << fail          << "\n"
        << "Total Revenue        : $" << rev         << "\n"
        << "Order Success Rate   : " << rate << "%\n"
        << "======================";
    logMessage(oss.str());
}

// Getters

int InventoryManager::getNumTotalProducts() const
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    return static_cast<int>(inventory.size());
}
int InventoryManager::getTotalOrders() const
{
    std::lock_guard<std::mutex> lock(statsMutex);
    return totalOrdersProcessed;
}
int InventoryManager::getSuccessfulOrderCount() const
{
    std::lock_guard<std::mutex> lock(statsMutex);
    return successfulOrders;
}
int InventoryManager::getFailedOrderCount() const
{
    std::lock_guard<std::mutex> lock(statsMutex);
    return failedOrders;
}
double InventoryManager::getSuccessRate() const
{
    std::lock_guard<std::mutex> lock(statsMutex);
    if (totalOrdersProcessed == 0) return 0.0;
    return static_cast<double>(successfulOrders) / totalOrdersProcessed * 100.0;
}
double InventoryManager::getTotalRevenue() const
{
    std::lock_guard<std::mutex> lock(statsMutex);
    return totalRevenue;
}
