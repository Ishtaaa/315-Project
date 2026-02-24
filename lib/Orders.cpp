#include "../include/Orders.h"
#include <sstream>
#include <iomanip>
#include <iostream>

//Constructor 
Orders:: Orders(int ordID, int prodID, int quant) :
    orderID(ordID),  productID(prodID), quantityOrdered(quant), orderStatus("Pending"){
    }

    int Orders::getOrderID() const{
        return orderID;
    }

    std::string Orders::getOrderStatus() const {
        return orderStatus;
    }

    int Orders:: getProductId() const{
        return productID;
    }

    int Orders:: getQuantityOrdered() const{
        return quantityOrdered;
    }

    void Orders::setOrderStatus(const std::string& newStatus){
        orderStatus=newStatus;
    }

    void Orders::displayOrder() const{
        std::cout << "Order: "<<orderID << 
        " | Product: " << productID <<
         " | Quantity: "<<quantityOrdered<<
         " | Status: "<< orderStatus;
    }
