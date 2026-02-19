# Nexus Logistics: Multi-Threaded Inventory & Trading System

A high-performance console application simulating real-world logistics operations. Handles thousands of simultaneous transactions across multiple warehouses while maintaining data integrity through advanced multi-threading and synchronization mechanisms.

## Features

- **Multi-Warehouse Management**: Coordinate inventory across distributed warehouse locations
- **Real-Time Transaction Processing**: Handle concurrent buy/sell operations without data corruption
- **Thread-Safe Operations**: Implements mutex for data consistency
- **Performance Monitoring**: Track system metrics (possibly)??

## Project Structure

```
Comp315-Project/
├── src/ (source for the application)
│   ├── Main.cpp
│   └── Menu.cpp
│   
├── lib/ (class implementations)
│   ├── Product.cpp
│   ├── Food.cpp
│   ├── InventoryManager.cpp
│   ├── Order.cpp
│   ├── Warehouse.cpp
│   ├── WarehouseNetwork.cpp
│   ├── Data.cpp  (loads sample products)
│   └── Electronics.cpp
├── include/ (class definitions)
│   ├── Product.h
│   ├── InventoryManager.h
│   ├── WarehouseNetwork.h
│   ├── Order.h
│   ├── Data.h
│   ├── Food.h
│   ├── Warehouse.h
│   └── Electronics.h
├── tests/ (unit tests)
│   ├── Inventory_test.cpp
│   └── Product_test.cpp
├── Readme.md
└── .gitignore
```
