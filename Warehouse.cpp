#include "Warehouse.h"

Warehouse::Warehouse(std::string id, std::string name, std::string loc,
              WarehouseType type, int capacity):
              warehouseID(id), warehouseName(name), location(loc), specialization(type), maxCapacity(capacity){

}

std::string Warehouse::getID() const{
    return warehouseID;
}

std::string Warehouse::getLocation() const{
    return location;
}

std::string Warehouse::getName() const{
    return warehouseName;
}

WarehouseType Warehouse::getSpecialization() const{
    return specialization;
}

