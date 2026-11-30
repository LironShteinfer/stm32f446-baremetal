@echo off
rem Build and run the host tests (PC gcc, not arm-none-eabi-gcc).
rem Run from anywhere:  tests\run_tests.bat

cd /d "%~dp0.."
if not exist build mkdir build

gcc -std=c11 -Wall -Wextra -Werror -funsigned-char -I Inc ^
    tests\test_main.c tests\test_ringbuf.c tests\test_cli.c ^
    Src\ringbuf.c Src\cli.c ^
    -o build\host_tests.exe
if errorlevel 1 exit /b 1

cd build
host_tests.exe
