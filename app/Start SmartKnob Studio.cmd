@echo off
title SmartKnob Studio
where python >nul 2>nul
if errorlevel 1 (py -3 "%~dp0serve.py") else (python "%~dp0serve.py")
if errorlevel 1 pause
