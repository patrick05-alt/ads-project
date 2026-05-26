@echo off
echo Compiling C++ Core Engine...
g++ -O3 main.cpp -o engine.exe
if %ERRORLEVEL% equ 0 (
    echo Compilation successful: engine.exe created.
) else (
    echo Compilation failed.
)
