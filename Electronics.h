#include <iostream>
using namespace std;
#include "Product.h";

class Electronics : public Product {
private:
    int warrantyMonths;
    std::string manufacturer;
    
public:
    Electronics(int id, std::string name, double price, int qty, 
                int warranty, std::string manuf);
    
    double calculateFinalPrice() const override {
        // 15% tax for electronics
        return getPrice() * 1.15;
    }
    
    std::string getProductInfo() const override {
        // Return formatted string with all info
        return Product::getProductInfo() + ", Warranty: " + to_string(warrantyMonths) + " months, Manufacturer: " + manufacturer;
    }
    
    int getWarranty() const { return warrantyMonths; }
    std::string getManufacturer() const { return manufacturer; }
};