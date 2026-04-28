#ifndef ELECTRONICS_H
#define ELECTRONICS_H

#include "Product.h"
#include <string>

class Electronics : public Product {
private:
    int warrantyMonths;
    std::string manufacturer;
    const double taxRate = 1.15;     // 15% tax for electronics
public:
    // Constructor
    Electronics(int id, std::string name, double price, int qty, 
                std::string category, bool specialHandling,
                int warranty, std::string manuf);
    
    // abstract methods
    double calculateFinalPrice() const override;
    std::string getProductInfo() const override;
    
    //  getters
    int getWarrantyMonths() const;
    std::string getManufacturer() const;
};

#endif 