@echo off
cd /d "%~dp0"
g++ -std=c++14 -O2 -static -I../Selfie-Aligner/SelfieAligner_LEDs -I../V1/src bridge.cpp ../V1/src/light_config.cpp ../V1/src/software_pwm.cpp -o controller.exe
if errorlevel 1 exit /b 1
