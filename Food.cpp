#include "../include/Food.h"
#include <sstream>
#include <iomanip>

Food::Food(int id, std::string name, double price, int qty,
           std::string category, bool specialHandling,
           std::string expiry, double discount)
    : Product(id, name, price, qty, category, specialHandling),
      expirationDate(expiry), discountRate(discount)
{

    // Validation
    if (discountRate < 0.0)
        discountRate = 0.0;
    if (discountRate > 1.0)
        discountRate = 1.0;
}

double Food::calculateFinalPrice() const
{
    // 5% tax for food, then apply discount
    double withTax = getPrice() * 1.05;
    return withTax * (1.0 - discountRate);
}

std::string Food::getProductInfo() const
{
    std::ostringstream oss;                    // works as string builder
    oss << std::fixed << std::setprecision(2); // only shows 2 decimal places for prices

    oss << "[FOOD] "
        << "ID: " << getProductID()
        << " | Name: " << getProductName()
        << " | Base Price: $" << getPrice()
        << " | Final Price: $" << calculateFinalPrice()
        << " | Stock: " << getQuantity()
        << " | Expires: " << expirationDate
        << " | Discount: " << (discountRate * 100) << "%";

    return oss.str();
}

std::string Food::getExpirationDate() const
{
    return expirationDate;
}

double Food::getDiscountRate() const
{
    return discountRate;
}