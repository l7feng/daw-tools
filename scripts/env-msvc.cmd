@echo off
rem ---------------------------------------------------------------------------
rem  MSVC / CMake / Ninja / Python detection for daw-tools build scripts.
rem  Sets: VCVARS, VSROOT, CMAKE_EXE, NINJA_EXE, NINJA_EXE_FWD, PYTHON_EXE
rem  Does NOT change the current directory and does NOT run vcvars itself;
rem  the caller does:  call "%~dp0env-msvc.cmd"  then  call "%VCVARS%"
rem  Probe order follows AGENTS.md: vswhere -> BuildEnv\vs2022-cpp ->
rem  C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools
rem ---------------------------------------------------------------------------
set "VCVARS="
set "VSROOT="
set "CMAKE_EXE="
set "NINJA_EXE="
set "NINJA_EXE_FWD="
set "PYTHON_EXE="

rem --- 1) Visual Studio via vswhere -------------------------------------------
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
  for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do set "VSROOT=%%i"
)
if defined VSROOT if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" set "VSROOT="
if defined VSROOT set "VCVARS=%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"

rem --- 2) Local BuildEnv copy -------------------------------------------------
if not defined VCVARS if exist "D:\Ai-Files\Tools\BuildEnv\vs2022-cpp\VC\Auxiliary\Build\vcvars64.bat" (
  set "VSROOT=D:\Ai-Files\Tools\BuildEnv\vs2022-cpp"
  set "VCVARS=%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
)

rem --- 3) VS 2022 Build Tools ------------------------------------------------
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
  set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools"
  set "VCVARS=%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
)

if not defined VCVARS (
  echo [env-msvc] ERROR: no vcvars64.bat found ^(vswhere / BuildEnv / BuildTools^).
  exit /b 1
)

rem --- CMake / Ninja: PATH first, then VS private copies, then BuildEnv ------
for %%c in (cmake.exe) do if not defined CMAKE_EXE if not "%%~$PATH:c"=="" set "CMAKE_EXE=%%~$PATH:c"
if not defined CMAKE_EXE if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_EXE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined CMAKE_EXE if exist "D:\Ai-Files\Tools\BuildEnv\vs2022-cpp\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_EXE=D:\Ai-Files\Tools\BuildEnv\vs2022-cpp\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

for %%n in (ninja.exe) do if not defined NINJA_EXE if not "%%~$PATH:n"=="" set "NINJA_EXE=%%~$PATH:n"
if not defined NINJA_EXE if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "NINJA_EXE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if not defined NINJA_EXE if exist "D:\Ai-Files\Tools\BuildEnv\vs2022-cpp\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "NINJA_EXE=D:\Ai-Files\Tools\BuildEnv\vs2022-cpp\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if defined NINJA_EXE set "NINJA_EXE_FWD=%NINJA_EXE:\=/%"

if not defined CMAKE_EXE (
  echo [env-msvc] ERROR: cmake.exe not found ^(PATH / VS / BuildEnv^).
  exit /b 1
)
if not defined NINJA_EXE (
  echo [env-msvc] ERROR: ninja.exe not found ^(PATH / VS / BuildEnv^).
  exit /b 1
)

rem --- Python: BuildEnv py312, then system Python 3.12, then py launcher ------
if exist "D:\Ai-Files\Tools\BuildEnv\py312\python.exe" set "PYTHON_EXE=D:\Ai-Files\Tools\BuildEnv\py312\python.exe"
if not defined PYTHON_EXE if exist "%ProgramFiles%\Python312\python.exe" set "PYTHON_EXE=%ProgramFiles%\Python312\python.exe"
if not defined PYTHON_EXE for %%p in (python.exe) do if not "%%~$PATH:p"=="" set "PYTHON_EXE=%%~$PATH:p"

exit /b 0