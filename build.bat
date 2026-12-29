@echo off
setlocal

if exist "C:\msys64\ucrt64\bin\gcc.exe" (
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
)

echo ========================================================
echo        ShopSmart C CGI Backend — Build Script
echo ========================================================

if not exist "cgi-bin" mkdir cgi-bin
if not exist "data\carts" mkdir data\carts
if not exist "assets\images" mkdir assets\images

where gcc >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] GCC compiler was not found on your PATH.
    echo Please ensure MSYS2 GCC is installed at C:\msys64\ucrt64\bin.
    exit /b 1
)

echo [1/2] Compiling ShopSmart CGI Executable...
gcc -std=c99 -Wall -Wextra -O2 backend\main.c backend\products.c backend\searching.c backend\sorting.c backend\avl.c backend\heap.c backend\trie.c backend\hashing.c backend\cart.c backend\cgi.c -o cgi-bin\shop.cgi -lm

if %ERRORLEVEL% EQU 0 (
    echo    [SUCCESS] cgi-bin\shop.cgi compiled successfully.
    copy /y cgi-bin\shop.cgi cgi-bin\shop.exe >nul
    echo    [SUCCESS] cgi-bin\shop.exe created.
) else (
    echo    [FAIL] Compilation failed with error code %ERRORLEVEL%.
    exit /b %ERRORLEVEL%
)

echo [2/2] Compiling Automated Test Suite...
gcc -std=c99 -Wall -Wextra -O2 tests\test_suite.c backend\products.c backend\searching.c backend\sorting.c backend\avl.c backend\heap.c backend\trie.c backend\hashing.c backend\cart.c backend\cgi.c -o tests\test_suite.exe -lm

if %ERRORLEVEL% EQU 0 (
    echo    [SUCCESS] tests\test_suite.exe compiled successfully.
) else (
    echo    [FAIL] Test suite compilation failed.
    exit /b %ERRORLEVEL%
)

echo ========================================================
echo Build Complete!
echo ========================================================
