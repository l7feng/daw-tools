@echo off
chcp 65001 >nul
cd /d "%~dp0.."
call "%~dp0env-msvc.cmd"
if errorlevel 1 exit /b 1
call "%VCVARS%"
if errorlevel 1 exit /b 1
"%CMAKE_EXE%" -S tests/backend -B build/backend -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM="%NINJA_EXE_FWD%"
if errorlevel 1 exit /b 1
"%CMAKE_EXE%" --build build/backend --target StudioMidiFixture_VST3 MidiVerify -j 4
exit /b %errorlevel%