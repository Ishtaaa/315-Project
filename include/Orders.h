#ifndef ORDERS_H
#define ORDERS_H

#include <string>

class Orders {
private:
    int orderID;
    int productID;
    int quantityOrdered;
    std::string orderStatus;

public:
    Orders(int orderID, int productID, int quantity);

    int getOrderID() const;
    int getProductId() const;
    int getQuantityOrdered() const;
    std::string getOrderStatus() const;

    void setOrderStatus(const std::string& status);

    void displayOrder() const;
};

#endif