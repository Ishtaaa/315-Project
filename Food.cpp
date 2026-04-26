#include "Food.h"
#include <sstream>
#include <iomanip>

// Food product. Adds an expiration date and a discount on top of base Product.
Food::Food(int id, std::string name, double price, int qty,
           std::string category, bool specialHandling,
           std::string expiry, double discount)
    : Product(id, name, price, qty, category, specialHandling),
      expirationDate(expiry), discountRate(discount)
{

    // Clamp the discount so it always stays between 0 and 100%.
    if (discountRate < 0.0)
        discountRate = 0.0;
    if (discountRate > 1.0)
        discountRate = 1.0;
}

double Food::calculateFinalPrice() const
{
    double withTax = getPrice() * taxRate;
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