@echo off
setlocal

pushd "%~dp0"

echo Compiling test_inventory...
g++ -std=c++17 -Wall -Wextra -g ^
  test_inventory.cpp ^
  InventoryManager.cpp ^
  Electronics.cpp ^
  Food.cpp ^
  Product.cpp ^
  Warehouse.cpp ^
  Order.cpp ^
  -o test_inventory.exe

if errorlevel 1 (
  echo Build failed (test_inventory).
  popd
  endlocal
  exit /b 1
)

echo Compiling test_multithreading...
g++ -std=c++17 -Wall -Wextra -g ^
  test_multithreading.cpp ^
  InventoryManager.cpp ^
  Electronics.cpp ^
  Food.cpp ^
  Product.cpp ^
  Warehouse.cpp ^
  Order.cpp ^
  -o test_multithreading.exe

if errorlevel 1 (
  echo Build failed (test_multithreading).
  popd
  endlocal
  exit /b 1
)

echo Build succeeded.
popd
endlocal
exit /b 0