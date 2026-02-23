#include <mutex>
#include <vector>
#include <thread>
#include <iostream>
#include "Product.h"
#include "InventoryManager.h"

InventoryManager::InventoryManager(std::vector<std::shared_ptr<Product>> products) {
    inventory = std::move(products);
    //constructor implementation - initializes the inventory using move for memory efficiency
}
void InventoryManager::addProduct(std::shared_ptr<Product> product) {
    inventory.push_back(product);
}

void InventoryManager::processOrder(int productID, int quantity) {
    // implementation of order processing - will be implemented in phase 2
}

void InventoryManager::displayInventory()       
{
    for (const auto product : inventory)      
        std::cout << product->getProductInfo() << '\n';
}

void InventoryManager::printMessage(const std::string message) {
    std::cout << message << std::endl;
}