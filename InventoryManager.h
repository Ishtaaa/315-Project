#ifndef INVENTORY_MANAGER_H
#define INVENTORY_MANAGER_H

#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include "Product.h"

class InventoryManager {
private:
    std::vector<std::shared_ptr<Product>> inventory; // shared inventory of products
    //void orderProcessingWorker(int threadID, int numOrders);

public:

   explicit InventoryManager(std::vector<std::shared_ptr<Product>> products); // constructor -- explicit so that it does not automatically convert from vector to InventoryManager
   void addProduct(std::shared_ptr<Product> product);
   void processOrder(int productID, int quantity); // processes an order for a given product ID and quantity, ensuring thread safety when accessing shared resources like inventory and statistics
   void displayInventory();
   void printMessage(const std::string message);

   
};
#endif 