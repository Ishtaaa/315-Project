#include "Product.h"
#include <iostream>

// Constructor: take all the common fields that every product has.
Product::Product(int id, std::string name, double price, int quantity,
                 std::string category, bool specialHandling)
    : productID(id), productName(name), price(price), quantity(quantity),
      category(category), requiresSpecialHandling(specialHandling)
{
}

// Getters
int Product::getProductID() const
{
    return productID;
}

std::string Product::getProductName() const
{
    return productName;
}

double Product::getPrice() const
{
    return price;
}

int Product::getQuantity() const
{
    return quantity;
}

std::string Product::getCategory() const
{
    return category;
}

bool Product::needsSpecialHandling() const
{
    return requiresSpecialHandling;
}

// Setters
void Product::setPrice(double newPrice)
{
    if (newPrice >= 0)
    {
        price = newPrice;
    }
}

void Product::setQuantity(int newQuantity)
{
    if (newQuantity >= 0)
    {
        quantity = newQuantity;
    }
}
//reduces by amount
void Product::reduceQuantity(int amount)
{
    if (amount <= quantity && amount > 0)
    {
        quantity -= amount;
    }
    else
    {
        std::cout << "Cannot reduce quantity by " << amount
                  << ". Current: " << quantity << std::endl;
    }
}

// increases by amount (used by cross-warehouse transfers)
void Product::increaseQuantity(int amount)
{
    if (amount > 0)
    {
        quantity += amount;
    }
}
