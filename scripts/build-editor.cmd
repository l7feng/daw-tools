@echo off
chcp 65001 >nul
cd /d "%~dp0.."
call "%~dp0env-msvc.cmd"
if errorlevel 1 exit /b 1
"%PYTHON_EXE%" scripts\prepare-validation.py
if errorlevel 1 exit /b 1
call "%VCVARS%"
if errorlevel 1 exit /b 1
"%CMAKE_EXE%" -S . -B build/editor -G Ninja -DCMAKE_BUILD_TYPE=Release -DSTUDIO_BUILD_ENGINE=ON -DCMAKE_MAKE_PROGRAM="%NINJA_EXE_FWD%"
if errorlevel 1 exit /b 1
"%CMAKE_EXE%" --build build/editor --target DawTools StudioTestGain_VST3 -j 4
exit /b %errorlevel%