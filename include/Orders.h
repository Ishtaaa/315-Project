#ifndef ORDERS_H
#define ORDERS_H

#include <string>
#include <iostream>

class Orders
{
private:  
    int orderID;
    int productID;
    int quantityOrdered;
    std::string orderStatus;

public:
    Orders(int OrderID, int productID, int quantity);

    int getOrderID() const;
    int getProductId() const;
    int getQuantityOrdered() const;
    std::string getOrderStatus() const;

    void setOrderStatus(std::string status);

    void displayOrder() const;

          

};

#endif