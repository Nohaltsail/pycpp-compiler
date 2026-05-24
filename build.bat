@echo off
setlocal

if not exist build mkdir build
cd build
cmake .. -G "MinGW Makefiles" 2>nul || cmake .. -G "NMake Makefiles" 2>nul || cmake ..
if errorlevel 1 (
    echo CMake configuration failed. Trying direct compilation...
    cd ..
    g++ -std=c++17 -O2 -o pycpp.exe main.cpp lexer.cpp parser.cpp semantic.cpp codegen.cpp
    if errorlevel 1 (
        echo Build failed.
        exit /b 1
    )
    echo Build successful: pycpp.exe
    exit /b 0
)

cmake --build .
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)

copy pycpp.exe .. >nul 2>&1
cd ..
echo Build successful: pycpp.exe
