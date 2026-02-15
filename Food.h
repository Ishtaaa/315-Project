#include <iostream>
using namespace std;
#include "Product.h";

class Food : public Product {
private:
    std::string expirationDate;
    double discountRate;  // 0.0 to 1.0
    
public:
    Food(int id, std::string name, double price, int qty,
                std::string expiry, double discount);
    
    double calculateFinalPrice() const override {
        // 5% tax, apply discount
        double taxed = getPrice() * 1.05;
        return taxed * (1.0 - discountRate);
    }
    
    std::string getProductInfo() const override {
        // Return formatted string with expiry info
        return Product::getProductInfo() + ", Expiration Date: " + expirationDate + ", Discount Rate: " + to_string(discountRate * 100) + "%";
    }
    
    std::string getExpirationDate() const { return expirationDate; }
    double getDiscount() const { return discountRate; }
};