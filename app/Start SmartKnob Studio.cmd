@echo off
rem *******************************************************************************
rem  PROJECT          SmartKnob
rem  COMP_ABBREV      (APP) SmartKnob Studio
rem  AUTHOR           Tanveer
rem *******************************************************************************
rem  Description      Starts the app
rem *******************************************************************************
title SmartKnob Studio
where python >nul 2>nul
if errorlevel 1 (py -3 "%~dp0serve.py") else (python "%~dp0serve.py")
if errorlevel 1 pause
