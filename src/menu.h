#ifndef MENU_H
#define MENU_H
//provides an outline to build menu system for the application -- implementation in menu.cpp
#include <memory>
#include "../include/InventoryManager.h"

class Menu {
private:
std::shared_ptr<InventoryManager> manager;
bool running;

void displayMainMenu() ;
void displaySeperator();
void displayHeader(const std::string& title);



void viewAllWarehouses();
void viewWarehouseInventory();
void displayAllProducts();
void searchByProduct();
void searchByCategory();
void searchByName();
void sortByPrice();
void sortByQuantity();
void sortByName();
void handleProcessOrder();
void displayStatistics();
void MultiThreadedDemoProcessing();

void clearScreen();
void pause();
int getIntInput(const std::string& prompt);

public:
explicit Menu(std::shared_ptr<InventoryManager> mgr);
void run();
};
#endif