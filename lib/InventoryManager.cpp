#include "../include/InventoryManager.h"
#include "../include/Product.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <sstream>

InventoryManager::InventoryManager(std::shared_ptr<WarehouseNetwork> warehouseNetwork)
    : network(std::move(warehouseNetwork)), nextOrderID(1),
      totalOrdersProcessed(0), successfulOrders(0), failedOrders(0), totalRevenue(0.0) {}

Orders InventoryManager::createOrder(int productID, int quantity) {
    std::lock_guard<std::mutex> lock(managerMutex);
    Orders order(nextOrderID++, productID, quantity);
    return order;
}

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

void InventoryManager::logMessage(const std::string& message) const {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << message << std::endl;
}

bool InventoryManager::processOrder(int productID, int quantity) {
    Orders order = createOrder(productID, quantity);
    return processOrder(order);
}

bool InventoryManager::processOrder(const Orders& order) {
    int productID = order.getProductId();
    int quantity = order.getQuantityOrdered();
    bool success = network && network->processOrder(productID, quantity);

    double revenue = 0.0;
    if (success) {
        auto product = network->findProduct(productID);
        if (product) revenue = product->calculateFinalPrice() * quantity;
    }
    updateStatistics(success, revenue);

    Orders copy(order);
    copy.setOrderStatus(success ? "Fulfilled" : "Failed");
    {
        std::lock_guard<std::mutex> lock(orderHistoryMutex);
        orderHistory.push_back(std::move(copy));
    }

    return success;
}

void InventoryManager::simulateConcurrentOrders(int numThreads, int ordersPerThread) {
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    for (int t = 0; t < numThreads; ++t)
        threads.emplace_back(&InventoryManager::orderProcessingWorker, this, t, ordersPerThread);
    for (auto& th : threads)
        if (th.joinable()) th.join();
}

void InventoryManager::orderProcessingWorker(int threadID, int numOrders) {
    (void)threadID;
    if (!network) return;
    auto warehouses = network->getAllWarehouses();
    if (warehouses.empty()) return;
    for (int i = 0; i < numOrders; ++i) {
        auto products = network->getAllProducts();
        if (products.empty()) continue;
        size_t idx = static_cast<size_t>(i) % products.size();
        int productID = products[idx]->getProductID();
        int maxQty = products[idx]->getQuantity();
        int quantity = maxQty > 0 ? (1 + (i % maxQty)) : 1;
        processOrder(productID, quantity);
    }
}

std::shared_ptr<Product> InventoryManager::findProduct(int productID) const {
    return network ? network->findProduct(productID) : nullptr;
}

std::vector<std::shared_ptr<Product>> InventoryManager::getAllProducts() const {
    return network ? network->getAllProducts() : std::vector<std::shared_ptr<Product>>();
}

std::vector<std::shared_ptr<Product>> InventoryManager::searchByCategory(const std::string& category) const {
    auto all = getAllProducts();
    std::vector<std::shared_ptr<Product>> result;
    std::copy_if(all.begin(), all.end(), std::back_inserter(result),
        [&category](const std::shared_ptr<Product>& p) { return p && p->getCategory() == category; });
    return result;
}

std::vector<std::shared_ptr<Product>> InventoryManager::searchByWarehouse(const std::string& warehouseID) const {
    if (!network) return {};
    auto wh = network->getWarehouse(warehouseID);
    return wh ? wh->listAllProducts() : std::vector<std::shared_ptr<Product>>();
}

std::vector<std::shared_ptr<Product>> InventoryManager::sortProductsByPrice() const {
    auto v = getAllProducts();
    std::sort(v.begin(), v.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a && b && a->getPrice() < b->getPrice();
        });
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::sortProductsByQuantity() const {
    auto v = getAllProducts();
    std::sort(v.begin(), v.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a && b && a->getQuantity() < b->getQuantity();
        });
    return v;
}

std::vector<std::shared_ptr<Product>> InventoryManager::sortProductsByName() const {
    auto v = getAllProducts();
    std::sort(v.begin(), v.end(),
        [](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
            return a && b && a->getProductName() < b->getProductName();
        });
    return v;
}

std::vector<Orders> InventoryManager::getOrderHistory() const {
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    return orderHistory;
}

std::vector<Orders> InventoryManager::getSuccessfulOrders() const {
    std::vector<Orders> result;
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    std::copy_if(orderHistory.begin(), orderHistory.end(), std::back_inserter(result),
        [](const Orders& o) { return o.getOrderStatus() == "Fulfilled"; });
    return result;
}

std::vector<Orders> InventoryManager::getFailedOrders() const {
    std::vector<Orders> result;
    std::lock_guard<std::mutex> lock(orderHistoryMutex);
    std::copy_if(orderHistory.begin(), orderHistory.end(), std::back_inserter(result),
        [](const Orders& o) { return o.getOrderStatus() == "Failed"; });
    return result;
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
    return static_cast<double>(successfulOrders) / totalOrdersProcessed;
}

double InventoryManager::getTotalRevenue() const {
    std::lock_guard<std::mutex> lock(statsMutex);
    return totalRevenue;
}

int InventoryManager::getTotalProducts() const {
    return network ? network->getTotalProducts() : 0;
}

int InventoryManager::getTotalWarehouses() const {
    return network ? network->getTotalWarehouses() : 0;
}

void InventoryManager::displayAllProducts() const {
    auto products = getAllProducts();
    for (const auto& p : products)
        logMessage(p ? p->getProductInfo() : "(null)");
}

void InventoryManager::displayWarehouseStatus() const {
    if (network) network->displayNetworkStatus();
}

void InventoryManager::displayOrderHistory() const {
    auto history = getOrderHistory();
    for (const auto& o : history) {
        std::ostringstream oss;
        oss << "Order: " << o.getOrderID() << " | Product: " << o.getProductId()
            << " | Qty: " << o.getQuantityOrdered() << " | Status: " << o.getOrderStatus();
        logMessage(oss.str());
    }
}
