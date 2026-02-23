@echo off
echo ========================================
echo Building Phase 1 Integration Test
echo ========================================
echo.

REM Create output directory if it doesn't exist
if not exist output mkdir output

REM Clean old test files
echo Cleaning old test files...
del /Q output\Inventory_test.exe 2>nul
del /Q output\*.o 2>nul

echo.
echo ========================================
echo Compiling Source Files
echo ========================================
echo.

REM Compile Product.cpp
echo [1/8] Compiling Product.cpp...
g++ -std=c++17 -Iinclude -c lib/Product.cpp -o output/Product.o
if errorlevel 1 (
    echo ERROR: Product.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Electronics.cpp
echo [2/8] Compiling Electronics.cpp...
g++ -std=c++17 -Iinclude -c lib/Electronics.cpp -o output/Electronics.o
if errorlevel 1 (
    echo ERROR: Electronics.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Food.cpp
echo [3/8] Compiling Food.cpp...
g++ -std=c++17 -Iinclude -c lib/Food.cpp -o output/Food.o
if errorlevel 1 (
    echo ERROR: Food.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Orders.cpp
echo [4/8] Compiling Orders.cpp...
g++ -std=c++17 -Iinclude -c lib/Orders.cpp -o output/Orders.o
if errorlevel 1 (
    echo ERROR: Orders.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Warehouse.cpp
echo [5/8] Compiling Warehouse.cpp...
g++ -std=c++17 -Iinclude -c lib/Warehouse.cpp -o output/Warehouse.o
if errorlevel 1 (
    echo ERROR: Warehouse.cpp compilation failed
    pause
    exit /b 1
)

REM Compile InventoryManager.cpp
echo [7/8] Compiling InventoryManager.cpp...
g++ -std=c++17 -Iinclude -c lib/InventoryManager.cpp -o output/InventoryManager.o
if errorlevel 1 (
    echo ERROR: InventoryManager.cpp compilation failed
    pause
    exit /b 1
)

REM Compile WarehouseNetwork.cpp
echo [8/8] Compiling WarehouseNetwork.cpp...
g++ -std=c++17 -Iinclude -c lib/WarehouseNetwork.cpp -o output/WarehouseNetwork.o
if errorlevel 1 (
    echo ERROR: WarehouseNetwork.cpp compilation failed
    pause
    exit /b 1
)

REM Compile test file
echo Compiling Inventory_test.cpp...
g++ -std=c++17 -pthread -Iinclude -c tests/Inventory_test.cpp -o output/Inventory_test.o
if errorlevel 1 (
    echo ERROR: Inventory_test.cpp compilation failed
    pause
    exit /b 1
)

echo.
echo ========================================
echo Linking
echo ========================================
echo.

REM Link all object files
echo Linking test executable...
g++ -std=c++17 -pthread output/Product.o output/Electronics.o output/Food.o output/Orders.o output/Warehouse.o output/WarehouseNetwork.o output/InventoryManager.o output/Inventory_test.o -o output/Inventory_test.exe
if errorlevel 1 (
    echo ERROR: Linking failed
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build Successful!
echo ========================================
echo.
echo Test executable: output\Inventory_test.exe
echo.

REM Ask user if they want to run the test
runtest

:runtest
echo.
echo ========================================
echo Running Integration Test
echo ========================================
echo.
output\Inventory_test.exe
echo.
echo ========================================
echo Test Complete
echo ========================================
goto end

:end
echo.
pause