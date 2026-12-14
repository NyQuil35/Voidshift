@echo off
cd /d "%~dp0"
echo === VoidShift build ===
cmake -S . -B build -A x64
if errorlevel 1 goto fail
cmake --build build --config Release --target VoidShift_VST3
if errorlevel 1 goto fail

set SRC=build\VoidShift_artefacts\Release\VST3\VoidShift.vst3
set DST=%CommonProgramFiles%\VST3\VoidShift.vst3
echo.
echo Masolas ide: %DST%
xcopy /E /I /Y "%SRC%" "%DST%" >nul
if errorlevel 1 (
  echo.
  echo A masolas nem sikerult ^(valoszinuleg nincs rendszergazdai jog^).
  echo Masold kezzel a VoidShift.vst3 mappat ide: C:\Program Files\Common Files\VST3
  echo Forras: %CD%\%SRC%
  pause
  exit /b 0
)
echo.
echo KESZ! Nyisd meg az FL Studiot: Options - Manage plugins - Find installed plugins.
pause
exit /b 0

:fail
echo.
echo HIBA tortent a forditas kozben. Masold ki a fenti hibauzenetet es kuldd el nekem.
pause
exit /b 1
