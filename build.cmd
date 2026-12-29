@echo off
rem Run this from "x64 Native Tools Command Prompt for VS".
cd /d "%~dp0"
cl /nologo /O2 /W3 /utf-8 /std:c11 /D_CRT_SECURE_NO_WARNINGS happy-new-year.c
