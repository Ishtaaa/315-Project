 // header guard to prevent multiple inclusions everytime this header is included in a derived class
 //checks if it is defined, if not it defines it and includes the content of the header file. 
 //If it is defined and if so it skips the content to avoid redefinition errors  

#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>
#include <iostream>

// Base class for all products in the system. Derived classes provide
// their own pricing rules and display information.
class Product
{
protected: //  so derived classes can access if needed
    int productID;
    std::string productName;
    double price;
    int quantity;
    std::string category;
    bool requiresSpecialHandling;

public:
    // Constructor declaration 
    Product(int id, std::string name, double price, int quantity,
            std::string category, bool specialHandling);

    // Virtual destructor so deleting through a Product* is safe.
    virtual ~Product() = default;

    // Pure virtual methods - must be overridden by derived classes
    virtual double calculateFinalPrice() const = 0;
    virtual std::string getProductInfo() const = 0;

    // Getters
    int getProductID() const;
    std::string getProductName() const;
    double getPrice() const;
    int getQuantity() const;
    std::string getCategory() const;
    bool needsSpecialHandling() const;

    // Setters
    void setPrice(double newPrice);
    void setQuantity(int newQuantity);
    void reduceQuantity(int amount);
    void increaseQuantity(int amount);
};

#endif 