# Nexus Logistics: Multi-Threaded Inventory & Trading System

A high-performance console application simulating real-world logistics operations. Handles thousands of simultaneous transactions across multiple warehouses while maintaining data integrity through advanced multi-threading and synchronization mechanisms.

## Features

- **Multi-Warehouse Management**: Coordinate inventory across distributed warehouse locations
- **Real-Time Transaction Processing**: Handle concurrent buy/sell operations without data corruption
- **Thread-Safe Operations**: Implements locks, semaphores, and atomic operations for data consistency
- **Performance Monitoring**: Track system metrics and transaction throughput

## Project Structure

```
Comp315-Project/
├── src/
│   
├── lib/
│   ├── Product.cpp
│   ├── Food.cpp
│   └── Electronics.cpp
├── include/
│   ├── Product.h
│   ├── Food.h
│   └── Electronics.h
├── tests/
│   └── Product_test.cpp
├── Readme.md
└── .gitignore
```
