#ifndef FOOD_H 
#define FOOD_H

#include "Product.h"
#include <string>

class Food : public Product {
private:
    std::string expirationDate;
    double discountRate;  // 0.0 to 1.0 (0% to 100%)
    const double taxRate = 1.05; 
public:
    // Constructor
    Food(int id, std::string name, double price, int qty,
         std::string category, bool specialHandling,
         std::string expiry, double discount);
    
    // Override pure virtual methods
    double calculateFinalPrice() const override;
    std::string getProductInfo() const override;
    
    // getters
    std::string getExpirationDate() const;
    double getDiscountRate() const;
};

#endif // FOOD_H