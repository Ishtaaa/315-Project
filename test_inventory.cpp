#include <iostream>
#include <vector>
#include <memory>

#include "InventoryManager.h"
#include "Electronics.h"
#include "Food.h"

// Very simple test program for InventoryManager. This is not a full
// unit test framework, but it checks the main operations in one place.
int main() {
    std::cout << "Running InventoryManager tests..." << std::endl;

    std::shared_ptr<Product> phone = std::make_shared<Electronics>(
        1, "Phone", 500.0, 10, "Electronics", false, 24, "ACME");

    std::shared_ptr<Product> laptop = std::make_shared<Electronics>(
        2, "Laptop", 1000.0, 5, "Electronics", false, 12, "ACME");

    std::shared_ptr<Product> apple = std::make_shared<Food>(
        3, "Apple", 2.0, 50, "Food", false, "2026-12-31", 0.1);

    // Start the inventory with three products.
    std::vector<std::shared_ptr<Product>> initialProducts;
    initialProducts.push_back(phone);
    initialProducts.push_back(laptop);
    initialProducts.push_back(apple);

    // InventoryManager owns the logical inventory and order handling.
    InventoryManager manager(initialProducts);

    // Basic inventory size.
    if (manager.getNumTotalProducts() != 3) {
        std::cout << "Test failed: expected 3 products in inventory." << std::endl;
        return 1;
    }

    // getInventory should return the same number of items.
    std::vector<std::shared_ptr<Product>> inventoryList = manager.getInventory();
    if (inventoryList.size() != 3) {
        std::cout << "Test failed: getInventory size mismatch." << std::endl;
        return 1;
    }

    // searchByCategory should find only the electronics products.
    std::vector<std::shared_ptr<Product>> electronicsOnly = manager.searchByCategory("Electronics");
    if (electronicsOnly.size() != 2) {
        std::cout << "Test failed: expected 2 electronics products." << std::endl;
        return 1;
    }

    // restockProduct should increase the stock count.
    int oldQty = phone->getQuantity();
    manager.restockProduct(1, 5);
    if (phone->getQuantity() != oldQty + 5) {
        std::cout << "Test failed: restockProduct did not update quantity correctly." << std::endl;
        return 1;
    }

    // processOrder should reduce the stock count.
    manager.processOrder(1, 3);
    if (phone->getQuantity() != oldQty + 5 - 3) {
        std::cout << "Test failed: processOrder did not reduce quantity correctly." << std::endl;
        return 1;
    }

    // removeProduct should decrease the number of products.
    manager.removeProduct(3);
    if (manager.getNumTotalProducts() != 2) {
        std::cout << "Test failed: removeProduct did not change product count." << std::endl;
        return 1;
    }

    // updateProduct should swap the old phone with the new phone.
    std::shared_ptr<Product> newPhone = std::make_shared<Electronics>(
        1, "New Phone", 600.0, 8, "Electronics", false, 12, "ACME");
    manager.updateProduct(1, newPhone);

    std::vector<std::shared_ptr<Product>> updatedInventory = manager.getInventory();
    bool foundNewPhone = false;
    for (std::size_t i = 0; i < updatedInventory.size(); ++i) {
        if (updatedInventory[i]->getProductID() == 1 &&
            updatedInventory[i]->getProductName() == "New Phone") {
            foundNewPhone = true;
        }
    }

    if (!foundNewPhone) {
        std::cout << "Test failed: updateProduct did not replace the product correctly." << std::endl;
        return 1;
    }

    // findProductByID should locate the laptop by its ID.
    auto found = manager.findProductByID(2);
    if (!found || found->getProductName() != "Laptop") {
        std::cout << "Test failed: findProductByID did not find the correct product." << std::endl;
        return 1;
    }

    // Sorting by price (ascending).
    auto byPrice = manager.getSortedByPrice();
    if (byPrice.size() != 2 ||
        byPrice[0]->getPrice() > byPrice[1]->getPrice()) {
        std::cout << "Test failed: getSortedByPrice ordering incorrect." << std::endl;
        return 1;
    }

    // Sorting by quantity (ascending).
    auto byQuantity = manager.getSortedByQuantity();
    if (byQuantity.size() != 2 ||
        byQuantity[0]->getQuantity() > byQuantity[1]->getQuantity()) {
        std::cout << "Test failed: getSortedByQuantity ordering incorrect." << std::endl;
        return 1;
    }

    // Sorting by name (ascending lexicographically).
    auto byName = manager.getSortedByName();
    if (byName.size() != 2 ||
        byName[0]->getProductName() > byName[1]->getProductName()) {
        std::cout << "Test failed: getSortedByName ordering incorrect." << std::endl;
        return 1;
    }

    std::cout << "All tests passed." << std::endl;
    return 0;
}
