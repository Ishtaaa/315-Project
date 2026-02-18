@echo off
echo ========================================
echo Building COMP315 Project
echo ========================================

REM Create output directory if it doesn't exist
if not exist output mkdir output

REM Clean old files
echo Cleaning old build files...
del /Q output\*.o 2>nul
del /Q output\*.exe 2>nul

REM Compile Product.cpp
echo Compiling Product.cpp...
g++ -std=c++17 -Iinclude -c lib/Product.cpp -o output/Product.o
if errorlevel 1 (
    echo ERROR: Product.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Electronics.cpp
echo Compiling Electronics.cpp...
g++ -std=c++17 -Iinclude -c lib/Electronics.cpp -o output/Electronics.o
if errorlevel 1 (
    echo ERROR: Electronics.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Food.cpp
echo Compiling Food.cpp...
g++ -std=c++17 -Iinclude -c lib/Food.cpp -o output/Food.o
if errorlevel 1 (
    echo ERROR: Food.cpp compilation failed
    pause
    exit /b 1
)

REM Compile Product_test.cpp
echo Compiling Product_test.cpp...
g++ -std=c++17 -Iinclude -c tests/Product_test.cpp -o output/Product_test.o
if errorlevel 1 (
    echo ERROR: Product_test.cpp compilation failed
    pause
    exit /b 1
)

REM Link everything
echo Linking...
g++ -std=c++17 output/Product.o output/Electronics.o output/Food.o output/Product_test.o -o output/Product_test.exe
if errorlevel 1 (
    echo ERROR: Linking failed
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build successful!
echo Executable: output\Product_test.exe
echo ========================================
echo.

REM Optional: Run the test automatically
choice /C YN /M "Run tests now?"
if errorlevel 2 goto end
if errorlevel 1 goto runtest

:runtest
echo.
echo Running tests...
echo ========================================
output\Product_test.exe
echo ========================================

:end
pause