@echo off
rem Runs the program on the assignment's points file.
rem Usage: spline_ribbon.exe <points.txt> <texture.png|jpg> <width> [options]
cd /d "%~dp0"

set EXE=build\Release\spline_ribbon.exe
if not exist "%EXE%" set EXE=bin\spline_ribbon.exe
if not exist "%EXE%" (
    echo spline_ribbon.exe not found. Build it with CMake first, see README.md.
    pause
    exit /b 1
)

"%EXE%" data\points.txt data\road.png 0.6
if errorlevel 1 pause
