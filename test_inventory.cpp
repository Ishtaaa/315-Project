#include <iostream>
#include <vector>
#include <memory>

#include "InventoryManager.h"
#include "Electronics.h"
#include "Food.h"

int main() {
    std::cout << "Running InventoryManager and Product tests..." << std::endl;

    std::shared_ptr<Product> phone = std::make_shared<Electronics>(
        1, "Phone", 500.0, 10, "Electronics", false, 24, "ACME");

    std::shared_ptr<Product> laptop = std::make_shared<Electronics>(
        2, "Laptop", 1000.0, 5, "Electronics", false, 12, "ACME");

    std::shared_ptr<Product> apple = std::make_shared<Food>(
        3, "Apple", 2.0, 50, "Food", false, "2026-12-31", 0.1);

    std::vector<std::shared_ptr<Product>> initialProducts;
    initialProducts.push_back(phone);
    initialProducts.push_back(laptop);
    initialProducts.push_back(apple);

    InventoryManager manager(initialProducts);

    if (manager.getNumTotalProducts() != 3) {
        std::cout << "Test failed: expected 3 products in inventory." << std::endl;
        return 1;
    }

    std::vector<std::shared_ptr<Product>> inventoryList = manager.getInventory();
    if (inventoryList.size() != 3) {
        std::cout << "Test failed: getInventory size mismatch." << std::endl;
        return 1;
    }

    std::vector<std::shared_ptr<Product>> electronicsOnly = manager.searchByCategory("Electronics");
    if (electronicsOnly.size() != 2) {
        std::cout << "Test failed: expected 2 electronics products." << std::endl;
        return 1;
    }

    int oldQty = phone->getQuantity();
    manager.restockProduct(1, 5);
    if (phone->getQuantity() != oldQty + 5) {
        std::cout << "Test failed: restockProduct did not update quantity correctly." << std::endl;
        return 1;
    }

    manager.processOrder(1, 3);
    if (phone->getQuantity() != oldQty + 5 - 3) {
        std::cout << "Test failed: processOrder did not reduce quantity correctly." << std::endl;
        return 1;
    }

    manager.removeProduct(3);
    if (manager.getNumTotalProducts() != 2) {
        std::cout << "Test failed: removeProduct did not change product count." << std::endl;
        return 1;
    }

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

    std::cout << "All tests passed." << std::endl;
    return 0;
}
