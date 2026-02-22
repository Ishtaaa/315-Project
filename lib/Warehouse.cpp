#include "../include/Warehouse.h"
#include <sstream>
#include <iomanip>

Warehouse:: Warehouse(std::string id, std::string name, std::string loc, 
              WarehouseType type, int capacity)
        : warehouseID(id), warehouseName(name), location(loc), specialization(type), maxCapacity(capacity)

{
}

//getters 
std::string Warehouse::getID() const {
    return warehouseID;
}
 std::string Warehouse::getName() const{
    return  warehouseName;
 }

 std::string Warehouse:: getLocation() const {
    return location;
 }

 WarehouseType Warehouse::getSpecialization() const {
    return specialization;
 }

 int Warehouse:: getCurrentCapacity() const {
    return maxCapacity;
 }


 