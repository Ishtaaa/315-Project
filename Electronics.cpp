#include "Electronics.h"
#include <sstream>
#include <iomanip>

// Electronics product. Adds warranty and manufacturer on top of base Product.
Electronics::Electronics(int id, std::string name, double price, int qty,
                         std::string category, bool specialHandling,
                         int warranty, std::string manuf)
    : Product(id, name, price, qty, category, specialHandling),
      warrantyMonths(warranty), manufacturer(manuf)
{
}

double Electronics::calculateFinalPrice() const
{
    // Apply 15% tax for electronics.
    return getPrice() * taxRate;
}

std::string Electronics::getProductInfo() const
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    oss << "[ELECTRONICS] "
        << "ID: " << getProductID()
        << " | Name: " << getProductName()
        << " | Base Price: $" << getPrice()
        << " | Final Price: $" << calculateFinalPrice()
        << " | Stock: " << getQuantity()
        << " | Warranty: " << warrantyMonths << " months"
        << " | Manufacturer: " << manufacturer;

    return oss.str();
}

int Electronics::getWarrantyMonths() const
{
    return warrantyMonths;
}

std::string Electronics::getManufacturer() const
{
    return manufacturer;
}