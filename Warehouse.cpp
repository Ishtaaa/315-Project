#include "Warehouse.h"

Warehouse::Warehouse(std::string id, std::string name, std::string loc,
              WarehouseType type, int capacity):
              warehouseID(id), warehouseName(name), location(loc), specialization(type), maxCapacity(capacity){

}



