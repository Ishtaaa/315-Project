#ifndef ORDER_H
#define ORDER_H

#include <string>

class Order {
private:
    int orderID;
    int productID;
    int quantityOrdered;
    std::string orderStatus;

public:
    Order(int orderID, int productID, int quantity);

    int getOrderID() const;
    int getProductId() const;
    int getQuantityOrdered() const;
    std::string getOrderStatus() const;

    void setOrderStatus(const std::string& status);

    void displayOrder() const;
};

#endif