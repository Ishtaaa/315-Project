#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "../WarehouseNetwork.h"
#include "../InventoryManager.h"
#include "../Warehouse.h"
#include "../Electronics.h"
#include "../Food.h"

class Phase2Test : public ::testing::Test {
protected:
    void SetUp() override {
        auto product1 = std::make_shared<Electronics>(
            101, "Laptop", 999.99, 50, "Electronics", false, 12, "Dell");
        auto product2 = std::make_shared<Electronics>(
            102, "Mouse", 29.99, 200, "Electronics", false, 12, "Logitech");
        auto product3 = std::make_shared<Food>(
            103, "Desk Chair", 199.99, 30, "Furniture", false, "2026-12-31", 0.0);
        auto product4 = std::make_shared<Electronics>(
            104, "Monitor", 349.99, 75, "Electronics", false, 12, "Samsung");

        products = {product1, product2, product3, product4};

        warehouse1 = std::make_shared<Warehouse>(
            "WH001", "East Hub", "New York", WarehouseType::GENERAL, 1000);
        warehouse2 = std::make_shared<Warehouse>(
            "WH002", "West Hub", "Los Angeles", WarehouseType::GENERAL, 1000);

        warehouse1->addProduct(product1);
        warehouse1->addProduct(product2);
        warehouse2->addProduct(product3);
        warehouse2->addProduct(product4);

        network.addWarehouse(warehouse1);
        network.addWarehouse(warehouse2);

        invManager = std::make_unique<InventoryManager>(products);
    }

    WarehouseNetwork network;
    std::shared_ptr<Warehouse> warehouse1;
    std::shared_ptr<Warehouse> warehouse2;
    std::vector<std::shared_ptr<Product>> products;
    std::unique_ptr<InventoryManager> invManager;
};

// WarehouseNetwork Tests
TEST_F(Phase2Test, AddWarehouse) {
    auto warehouse3 = std::make_shared<Warehouse>(
        "WH003", "Central", "Chicago", WarehouseType::GENERAL, 500);
    network.addWarehouse(warehouse3);
    EXPECT_EQ(network.getTotalWarehouses(), 3);
}

TEST_F(Phase2Test, GetWarehouseByID) {
    auto found = network.getWarehouse("WH001");
    EXPECT_NE(found, nullptr);
    EXPECT_EQ(found->getID(), "WH001");
}

TEST_F(Phase2Test, GetWarehouseByIDNotFound) {
    auto found = network.getWarehouse("WH999");
    EXPECT_EQ(found, nullptr);
}

TEST_F(Phase2Test, GetAllWarehouses) {
    auto all = network.getAllWarehouses();
    EXPECT_EQ(all.size(), 2);
}

TEST_F(Phase2Test, FindProduct) {
    auto product = network.findProduct(101);
    EXPECT_NE(product, nullptr);
    EXPECT_EQ(product->getProductID(), 101);
}

TEST_F(Phase2Test, FindProductNotFound) {
    auto product = network.findProduct(999);
    EXPECT_EQ(product, nullptr);
}

TEST_F(Phase2Test, FindWarehouseWithProduct) {
    auto warehouse = network.findWarehouseWithProduct(101);
    EXPECT_NE(warehouse, nullptr);
    EXPECT_EQ(warehouse->getID(), "WH001");
}

TEST_F(Phase2Test, GetAllProducts) {
    auto allProducts = network.getAllProducts();
    EXPECT_EQ(allProducts.size(), 4);
}

TEST_F(Phase2Test, ProcessOrderSuccess) {
    bool result = network.processOrder(101, 10);
    EXPECT_TRUE(result);
}

TEST_F(Phase2Test, ProcessOrderInsufficientStock) {
    bool result = network.processOrder(101, 1000);
    EXPECT_FALSE(result);
}

TEST_F(Phase2Test, GetTotalProducts) {
    int total = network.getTotalProducts();
    EXPECT_EQ(total, 355); // 50 + 200 + 30 + 75
}

TEST_F(Phase2Test, GetTotalWarehouses) {
    int total = network.getTotalWarehouses();
    EXPECT_EQ(total, 2);
}

TEST_F(Phase2Test, GetTotalSystemValue) {
    double value = network.getTotalSystemValue();
    EXPECT_GT(value, 0);
}

TEST_F(Phase2Test, GetTotalSystemRevenue) {
    network.processOrder(102, 5);
    double revenue = network.getTotalSystemRevenue();
    EXPECT_GT(revenue, 0);
}

// InventoryManager Tests
TEST_F(Phase2Test, AddProductToInventory) {
    auto newProduct = std::make_shared<Electronics>(
        105, "Keyboard", 79.99, 100, "Electronics", false, 12, "KeyCo");
    invManager->addProduct(newProduct);
    auto found = invManager->findProductByID(105);
    EXPECT_NE(found, nullptr);
}

TEST_F(Phase2Test, RemoveProductFromInventory) {
    invManager->removeProduct(101);
    auto found = invManager->findProductByID(101);
    EXPECT_EQ(found, nullptr);
}

TEST_F(Phase2Test, UpdateProduct) {
    auto updated = std::make_shared<Electronics>(
        101, "Laptop Updated", 1099.99, 40, "Electronics", false, 12, "Dell");
    invManager->updateProduct(101, updated);
    auto found = invManager->findProductByID(101);
    EXPECT_EQ(found->getProductName(), "Laptop Updated");
}

TEST_F(Phase2Test, RestockProduct) {
    invManager->restockProduct(101, 25);
    auto product = invManager->findProductByID(101);
    EXPECT_EQ(product->getQuantity(), 75); // 50 + 25
}

TEST_F(Phase2Test, ProcessOrderViaInventoryManager) {
    invManager->processOrder(101, 5);
    auto product = invManager->findProductByID(101);
    EXPECT_EQ(product->getQuantity(), 45); // 50 - 5
}

TEST_F(Phase2Test, FindProductByID) {
    auto found = invManager->findProductByID(102);
    EXPECT_NE(found, nullptr);
    EXPECT_EQ(found->getProductID(), 102);
}

TEST_F(Phase2Test, SearchByCategory) {
    auto electronics = invManager->searchByCategory("Electronics");
    EXPECT_EQ(electronics.size(), 3);
}

TEST_F(Phase2Test, GetInventory) {
    auto inventory = invManager->getInventory();
    EXPECT_EQ(inventory.size(), 4);
}

TEST_F(Phase2Test, GetSortedByPrice) {
    auto sorted = invManager->getSortedByPrice();
    EXPECT_EQ(sorted.size(), 4);
    EXPECT_LT(sorted[0]->getPrice(), sorted[sorted.size() - 1]->getPrice());
}

TEST_F(Phase2Test, GetSortedByQuantity) {
    auto sorted = invManager->getSortedByQuantity();
    EXPECT_EQ(sorted.size(), 4);
    EXPECT_LE(sorted[0]->getQuantity(), sorted[sorted.size() - 1]->getQuantity());
}

TEST_F(Phase2Test, GetSortedByName) {
    auto sorted = invManager->getSortedByName();
    EXPECT_EQ(sorted.size(), 4);
}

TEST_F(Phase2Test, GetNumTotalProducts) {
    int num = invManager->getNumTotalProducts();
    EXPECT_EQ(num, 4);
}

TEST_F(Phase2Test, GetStatistics) {
    invManager->processOrder(101, 2);
    int totalOrders = invManager->getTotalOrders();
    EXPECT_GT(totalOrders, 0);
}

TEST_F(Phase2Test, SimulateConcurrentOrders) {
    invManager->simulateConcurrentOrders(3, 5);
    int totalOrders = invManager->getTotalOrders();
    EXPECT_GE(totalOrders, 0);
}

TEST_F(Phase2Test, DisplayNetworkStatus) {
    EXPECT_NO_THROW(network.displayNetworkStatus());
}

TEST_F(Phase2Test, DisplayAllInventories) {
    EXPECT_NO_THROW(network.displayAllInventories());
}

TEST_F(Phase2Test, DisplayInventory) {
    EXPECT_NO_THROW(invManager->displayInventory());
}

TEST_F(Phase2Test, DisplayStatistics) {
    EXPECT_NO_THROW(invManager->displayStatistics());
}
