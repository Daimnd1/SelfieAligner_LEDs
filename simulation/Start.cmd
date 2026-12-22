@echo off
cd /d "%~dp0"
call build.cmd
if errorlevel 1 (
    pause
    exit /b 1
)
python run.py
if errorlevel 1 pause
