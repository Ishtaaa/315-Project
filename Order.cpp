#include "Order.h"
#include <iostream>

// Simple value object that represents a single order.
Order::Order(int ordID, int prodID, int quant)
    : orderID(ordID), productID(prodID), quantityOrdered(quant), orderStatus("Pending") {}

int Order::getOrderID() const {
    return orderID;
}

std::string Order::getOrderStatus() const {
    return orderStatus;
}

int Order::getProductId() const {
    return productID;
}

int Order::getQuantityOrdered() const {
    return quantityOrdered;
}

void Order::setOrderStatus(const std::string& newStatus) {
    orderStatus = newStatus;
}

void Order::displayOrder() const {
    std::cout << "Order: " << orderID
              << " | Product: " << productID
              << " | Quantity: " << quantityOrdered
              << " | Status: " << orderStatus << std::endl;
}
