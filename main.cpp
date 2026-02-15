#include <iostream>
using namespace std; 

class Product {
    private :
    int productID;
    std::string productName;
    double price;
    int quantity;
    std::string category;
    
    public :
    Product(int id, std::string name, double price, int quantity, std::string category) {
        this->productID = id;
        this->productName = name;
        this->price = price;
        this->quantity = quantity;
        this->category = category;
    };
    virtual ~Product() = default;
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

    

};