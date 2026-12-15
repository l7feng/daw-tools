@echo off
chcp 65001 >nul
cd /d "%~dp0.."
call "%~dp0env-msvc.cmd"
if errorlevel 1 exit /b 1
call "%VCVARS%"
if errorlevel 1 exit /b 1
"%CMAKE_EXE%" -S . -B build/editor -G Ninja -DCMAKE_BUILD_TYPE=Release -DSTUDIO_BUILD_ENGINE=ON -DCMAKE_MAKE_PROGRAM="%NINJA_EXE_FWD%"
if errorlevel 1 exit /b 1
"%PYTHON_EXE%" -c "from pathlib import Path; p=Path('build/editor/build.ninja'); p.with_name('build-verified.ninja').write_text(p.read_text(encoding='utf-8').replace('DAW Tools.exe','DAW Tools Verified.exe'),encoding='utf-8')"
if errorlevel 1 exit /b 1
"%NINJA_EXE%" -C build/editor -f build-verified.ninja DawTools StudioTestGain_VST3 -j 4
exit /b %errorlevel%