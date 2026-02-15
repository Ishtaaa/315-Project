#include <cassert>
#include <iostream>
#include "Product.h"

int main() {
    Product p(101, "Laptop", 1500.00, 10, "Electronics" , true);

    // Test getters
    assert(p.getProductID() == 101);
    assert(p.getProductName() == "Laptop");
    assert(p.getPrice() == 1500.00);
    assert(p.getQuantity() == 10);
    assert(p.getCategory() == "Electronics");

    // Test setPrice
    p.setPrice(1200.00);
    assert(p.getPrice() == 1200.00);

    // Test setQuantity
    p.setQuantity(20);
    assert(p.getQuantity() == 20);

    // Test reduceQuantity (valid case)
    p.reduceQuantity(5);
    assert(p.getQuantity() == 15);

    // Test reduceQuantity (invalid case)
    p.reduceQuantity(100);  // Should NOT change quantity
    assert(p.getQuantity() == 15);

    std::cout << "All tests passed successfully!" << std::endl;
    return 0;
}
