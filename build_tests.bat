@echo off
setlocal

echo Compiling test_inventory...
g++ -std=c++17 -Wall -Wextra -g ^
  test_inventory.cpp ^
  InventoryManager.cpp ^
  Electronics.cpp ^
  Food.cpp ^
  Warehouse.cpp ^
  WarehouseNetwork.cpp ^
  Orders.cpp ^
  -o test_inventory.exe

if errorlevel 1 (
  echo Build failed.
  endlocal
  exit /b 1
)

echo Build succeeded.
endlocal
exit /b 0

//ai generated for compiling code in windows