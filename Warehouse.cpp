#include "Warehouse.h"
#include <iostream>

//constructor
Warehouse::Warehouse(std::string id, std::string name, std::string loc,
              WarehouseType type, int capacity):
              warehouseID(id), warehouseName(name), location(loc), specialization(type), maxCapacity(capacity){

}

//getters
//these 4 are implemented in the Warehouse.h class
//std::string Warehouse::getID() const{
 //   return warehouseID;
//}

//std::string Warehouse::getLocation() const{
 //   return location;
//}

//std::string Warehouse::getName() const{
 //   return warehouseName;
//}

//WarehouseType Warehouse::getSpecialization() const{
 //   return specialization;
//}

//checks if the product can be stored
//checks that type matches
bool Warehouse::canStoreProduct(std::shared_ptr<Product> product) const
{

    if (!product) return false;

    //if specialization matches
    if (specialization == WarehouseType::ELECTRONICS && product->getCategory() == "Electronics")
        return true;

    if (specialization == WarehouseType::FOOD && product->getCategory() == "Food")
        return true;

    if (specialization == WarehouseType::GENERAL)
        return true;

    //if type doesnt match then it cannot be stored
    return false;

}

//checks if max capacity has been reached
bool Warehouse::isFull()
{
    std::lock_guard<std::mutex> lock(inventoryMutex);
    return inventory.size() >= static_cast<size_t>(maxCapacity);

}

//product management

//uses stl algofind to check for product using unique product id
bool Warehouse::hasProduct(int productID) const // will use inventoryMutex to ensure thread safety when accessing the inventory map
{

    //lock guard uses mutex declared in .h
    std::lock_guard<std::mutex> lock(inventoryMutex);
    return inventory.find(productID) != inventory.end();
}

//add new product to inventory using a Product pointer
bool Warehouse::addProduct(std::shared_ptr<Product> product)
{

    std::lock_guard<std::mutex> lock(inventoryMutex);

    if (inventory.size() >= static_cast<size_t>(maxCapacity)) //checks if inventory if full/can hold more items
        return false;

    if (!canStoreProduct(product)) //check for type of warehouse
        return false;


    inventory[product->getProductID()] = product;
    return true; //returns true if product was added

}

//remove product from inventory
bool Warehouse::removeProduct(int productID)
{

    std::lock_guard<std::mutex> lock(inventoryMutex);

    auto it = inventory.find(productID); //ensure product actually is in inventory

    if (it == inventory.end())
        return false;

    inventory.erase(it);
    return true; //returns true if item was removed
}

//gets correspodning product being searched for using unique product id
std::shared_ptr<Product> Warehouse::getProduct(int productID)
{

    //locks
    std::lock_guard<std::mutex> lock(inventoryMutex);

    //stl algo that gets the corresponding prod using the unique id
    auto it = inventory.find(productID);

    //this gets the "second" (key value) which is the product name and returns
    if (it != inventory.end())
        return it->second;

    return nullptr; //return null

}

//returns a vector containing all products in stock
std::vector<std::shared_ptr<Product>> Warehouse::listAllProducts() const
{
    
    std::lock_guard<std::mutex> lock(inventoryMutex);

    //create vector to return
    std::vector<std::shared_ptr<Product>> products;

    for (auto &pair : inventory)
    {
        //pushes value from key value pair in the container
        products.push_back(pair.second);
    }

    return products;
}


// Cross-warehouse transfer — deadlock-safe.
// std::scoped_lock internally calls std::lock() which uses a deadlock-avoidance
// algorithm (try-lock + back-off). Two threads calling transferStock with reversed
// source/dest will NEVER deadlock, regardless of which thread acquires first.
bool Warehouse::transferStock(int productID, Warehouse* dest, int quantity)
{
    if (!dest || quantity <= 0 || dest == this) return false;

    // Acquire both inventoryMutexes atomically — ordering does not matter.
    std::scoped_lock both(inventoryMutex, dest->inventoryMutex);

    auto srcIt = inventory.find(productID);
    if (srcIt == inventory.end()) return false;
    if (srcIt->second->getQuantity() < quantity) return false;

    auto dstIt = dest->inventory.find(productID);
    if (dstIt == dest->inventory.end()) return false;

    srcIt->second->reduceQuantity(quantity);
    dstIt->second->increaseQuantity(quantity);
    return true;
}

//order processing

//process an order
bool Warehouse::processOrder(int productID,int quantity)
{
    std::lock_guard<std::mutex> lock(inventoryMutex);

    totalOrders++;

    auto it = inventory.find(productID);

    if (it==inventory.end()){
        failedOrders++;
        return false;
    }

    auto product = it->second;

    if (product->getQuantity()<quantity){
        failedOrders++;
        return false;
    }

    product->reduceQuantity(quantity);

    double revenue = product->calculateFinalPrice()*quantity;
    {
        std::lock_guard<std::mutex>statsLock (statsMutex);
        successfulOrders++;
        totalRevenue+=revenue;
    }
 return true;
}

//returns total units of product currently stocked (sum of quantities)
int Warehouse::getTotalProducts() 
{

    std::lock_guard<std::mutex> lock(inventoryMutex);
    int sum = 0;
    for (const auto& pair : inventory)
        sum += pair.second->getQuantity();
    return sum;

}

std::string Warehouse::getWarehouseInfo() const
{
    std::string type = (getSpecialization() == WarehouseType::ELECTRONICS) ? "ELECTRONICS"
                     : (getSpecialization() == WarehouseType::FOOD)        ? "FOOD"
                     :                                                        "GENERAL";
    return getName() + " [" + getID() + "] " + getLocation() + " | " + type;
}

//statistics
//getters and simple calculations and displays
int Warehouse::getTotalOrders() const
{
    return totalOrders;
}


int Warehouse::getSuccessfulOrders() const
{
    return successfulOrders;
}


int Warehouse::getFailedOrders() const
{
    return failedOrders;
}


double Warehouse::getTotalRevenue()const
{
    return totalRevenue;
}


double Warehouse::getSuccessRate()const
{

    if (totalOrders == 0)
        return 0.0;

    return (double)successfulOrders / totalOrders * 100;
}


double Warehouse::getTotalValue() const
{

    std::lock_guard<std::mutex>lock(inventoryMutex);
    double total = 0;

    for (const auto& pair : inventory){
        auto product = pair.second;
        total +=product->calculateFinalPrice()*product->getQuantity();

    }
    return total;

}


// getCurrentCapacity() const;

//display
    
//display done on console for now
//will change to gui if implemented later
void Warehouse::displayInventory() 
{

    //lock
    std::lock_guard<std::mutex> lock(inventoryMutex);

    std::cout << "Inventory of " << warehouseName << std::endl;

    //loop through structure
    for (const auto &pair : inventory)
    {
        std::cout << "Product ID: " << pair.first
                  << " | Name: " << pair.second->getProductName()
                  << " | Quantity: " << pair.second->getQuantity()
                  << std::endl;
    }

}

//displays the details for relevant warehouse
void Warehouse::displayWarehouseInfo() 
{
    //display warehouse attributes
    std::cout << "Warehouse ID: " << warehouseID << std::endl;
    std::cout << "Name: " << warehouseName << std::endl;
    std::cout << "Location: " << location << std::endl;
    std::cout << "Total Products: " << getTotalProducts() << std::endl;

}

