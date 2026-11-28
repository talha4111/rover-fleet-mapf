@echo off
cd /d "%~dp0"
taskkill /F /IM roverfleet.exe >nul 2>&1

if not exist "build\roverfleet.exe" (
    echo Building RoverFleet MAPF...
    cmake -B build -G Ninja
    cmake --build build
)

echo Starting RoverFleet MAPF C++20 Engine at http://localhost:8080 ...
start "RoverFleet MAPF Engine" cmd /k "build\roverfleet.exe --serve 8080"
timeout /t 1 /nobreak >nul
start "" "http://localhost:8080"
