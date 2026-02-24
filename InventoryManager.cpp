#include <mutex>
#include <vector>
#include <thread>
#include <iostream>
#include "Product.h"
#include "InventoryManager.h"

InventoryManager::InventoryManager(std::vector<std::shared_ptr<Product>> products) {
    for (auto product : products) {
        inventory[product->getProductID()] = product; // using product ID as key for easy access
    }
    //constructor implementation - initializes the inventory using move for memory efficiency
    // will be changed to pull inventory data from warehouseNetwork in phase 2
}
void InventoryManager::addProduct(std::shared_ptr<Product> product) {
    inventory[product->getProductID()] = product; // add or update product in inventory
}

void InventoryManager::processOrder(int productID, int quantity) {
    // will be implemented with multithreading in phase 2

    auto it = inventory.find(productID);

    if (it == inventory.end()) {
        printMessage("Product not found for order.");
        return;
    }

    if (quantity <= 0) {
        printMessage("Quantity must be greater than zero.");
        return;
    }

    int currentQty = it->second->getQuantity();

    if (currentQty < quantity) {
        printMessage("Not enough stock to process order.");
        return;
    }

    it->second->setQuantity(currentQty - quantity);
    printMessage("Order processed successfully.");
}

void InventoryManager::displayInventory() const       
{
    for ( auto [id, product] : inventory) {
        std::cout << product->getProductInfo() << '\n';
    }
}
void InventoryManager::printMessage(const std::string message) {
    std::cout << message << std::endl;
}

void InventoryManager::removeProduct(int productID) {
    inventory.erase(productID); // removes product -- look into deletion with shared_ptr in phase 2
}

void InventoryManager::updateProduct(int productID, std::shared_ptr<Product> updatedProduct) {
    inventory[productID] = updatedProduct; // updates product details -- will be used for price changes, etc.
}

void InventoryManager::restockProduct(int productID, int additionalQuantity) {
    auto it = inventory.find(productID);
    if (it != inventory.end()) {
        int currentQty = it->second->getQuantity();
        it->second->setQuantity(currentQty + additionalQuantity); // increases quantity of product
    }
}

std::vector<std::shared_ptr<Product>> InventoryManager::getInventory() const {
    std::vector<std::shared_ptr<Product>> result;

    for (const auto &entry : inventory) {
        result.push_back(entry.second);
    }

    return result;
}

std::vector<std::shared_ptr<Product>> InventoryManager::searchByCategory(const std::string category) const {
    std::vector<std::shared_ptr<Product>> matches;

    for (const auto &entry : inventory) {
        if (entry.second->getCategory() == category) {
            matches.push_back(entry.second);
        }
    }

    return matches;
}

int InventoryManager::getNumTotalProducts() const {
    return static_cast<int>(inventory.size());
}