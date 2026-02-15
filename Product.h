#include <iostream>
using namespace std; 

class Product {
    private :
    int productID;
    std::string productName;
    double price;
    int quantity;
    std::string category;
    bool requiresSpecialHandling;
    
    public :
    Product(int id, std::string name, double price, int quantity, std::string category, bool specialHandling ) {
        this->productID = id;
        this->productName = name;
        this->price = price;
        this->quantity = quantity;
        this->category = category;
        this->requiresSpecialHandling = specialHandling;
    };
    virtual ~Product() = default;
    virtual std::string getProductInfo() const {
        return "Product ID: " + std::to_string(productID) + ", Name: " + productName + ", Price: $" + std::to_string(price) + ", Quantity: " + std::to_string(quantity) + ", Category: " + category + ", Requires Special Handling: " + (requiresSpecialHandling ? "Yes" : "No")    ;
    }
    virtual double calculateFinalPrice() const {
        // Base price with no tax
        return price;
    }
    int getProductID() const {
        return productID;
    }
    std::string getProductName() const {
        return productName;
    }
    double getPrice() const {
        return price;
    }
    int getQuantity() const {
        return quantity;
    }
    std::string getCategory() const {
        return category;
    }

    void setPrice(double newPrice) {
        price = newPrice;
    }
    void setQuantity(int newQuantity) {
        quantity = newQuantity;
    }
    void reduceQuantity(int amount) {
        if (amount <= quantity) {
            quantity -= amount;
        } else {
            cout << "Not enough stock to reduce by " << amount << ". Current quantity: " << quantity << endl;
        }
    }
    

    

};