@echo off
setlocal
set SRC_DIR=%~dp0..
set BUILD_DIR=%~dp0build
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

cl /EHsc /I"%SRC_DIR%" /I"%SRC_DIR%\tests" ^
  "%SRC_DIR%\Product.cpp" ^
  "%SRC_DIR%\Electronics.cpp" ^
  "%SRC_DIR%\Food.cpp" ^
  "%SRC_DIR%\Order.cpp" ^
  "%SRC_DIR%\Warehouse.cpp" ^
  "%SRC_DIR%\WarehouseNetwork.cpp" ^
  "%SRC_DIR%\InventoryManager.cpp" ^
  "%SRC_DIR%\tests\test_phase2.cpp" ^
  /Fe"%BUILD_DIR%\test_phase2.exe" /std:c++17

if %errorlevel% neq 0 (
  echo Build failed
  exit /b %errorlevel%
)
echo Build succeeded
