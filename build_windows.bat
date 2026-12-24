@echo off
rem Builds VOCULATOR on a Windows PC. Needs Visual Studio 2022 with "Desktop development with C++" (which includes CMake) and Git.
rem Run it from "x64 Native Tools Command Prompt for VS 2022", so that cmake is found. The first run downloads JUCE.
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || (echo CMake was not found. Open "x64 Native Tools Command Prompt for VS 2022" and run this file from there. & exit /b 1)
where git >nul 2>nul || (echo Git was not found. Get it from https://git-scm.com & exit /b 1)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --target Voculator_VST3 --parallel || exit /b 1
echo.
echo Done. INSTALL.txt says how to install this folder:
echo %~dp0build\Voculator_artefacts\Release\VST3\VOCULATOR.vst3
