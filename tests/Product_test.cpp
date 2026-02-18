#include <iostream>
#include <memory>
#include <cassert>
#include "../include/Electronics.h"
#include "../include/Food.h"

//ai generated test code for Product hierarchy

int main() {
    std::cout << "=== Testing Product Hierarchy ===\n\n";
    
    // Test Electronics
    std::cout << "Creating Electronics product...\n";
    Electronics laptop(1001, "Dell XPS 15", 1299.99, 10, 
                      "Electronics", true, 24, "Dell");
    
    std::cout << laptop.getProductInfo() << "\n\n";
    
    // Test price calculation
    assert(laptop.getProductID() == 1001);
    assert(laptop.getProductName() == "Dell XPS 15");
    assert(laptop.getPrice() == 1299.99);
    
    double expectedFinal = 1299.99 * 1.15;
    assert(std::abs(laptop.calculateFinalPrice() - expectedFinal) < 0.01);
    std::cout << " Electronics price calculation correct\n";
    
    // Test quantity reduction
    laptop.reduceQuantity(3);
    assert(laptop.getQuantity() == 7);
    std::cout << " Quantity reduction works\n\n";
    
    // Test Food
    std::cout << "Creating Food product...\n";
    Food banana(2001, "Organic Bananas", 3.99, 200,
                "Produce", false, "2025-02-20", 0.10);
    
    std::cout << banana.getProductInfo() << "\n\n";
    
    // Test price calculation (5% tax, 10% discount)
    double expectedFoodFinal = (3.99 * 1.05) * 0.90;
    assert(std::abs(banana.calculateFinalPrice() - expectedFoodFinal) < 0.01);
    std::cout << " Food price calculation correct\n";
    
    // Test polymorphism with smart pointers
    std::cout << "\n=== Testing Polymorphism ===\n";
    
    std::shared_ptr<Product> product1 = std::make_shared<Electronics>(
        1002, "iPhone 15", 999.99, 50, "Electronics", true, 12, "Apple"
    );
    
    std::shared_ptr<Product> product2 = std::make_shared<Food>(
        2002, "Fresh Milk", 5.99, 100, "Dairy", true, "2025-02-18", 0.15
    );
    
    std::cout << "\nProduct 1 (via base pointer):\n";
    std::cout << product1->getProductInfo() << "\n";
    std::cout << "Final Price: $" << product1->calculateFinalPrice() << "\n";
    
    std::cout << "\nProduct 2 (via base pointer):\n";
    std::cout << product2->getProductInfo() << "\n";
    std::cout << "Final Price: $" << product2->calculateFinalPrice() << "\n";
    
    std::cout << "\n Polymorphism working correctly!\n";
    std::cout << "\n=== All Tests Passed! ===\n";
    
    return 0;
}