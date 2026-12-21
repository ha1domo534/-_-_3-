@echo off
rem Запуск по двойному щелчку. Параметр demo включает демонстрационные данные:
rem   scripts\run-windows.cmd demo
chcp 65001 > nul
if /I "%~1"=="demo" (
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-windows.ps1" -Demo
) else (
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-windows.ps1"
)
pause
