@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>nul || (echo Run in an x64 Native Tools Command Prompt for VS 2022. & exit /b 1)
if not exist build mkdir build
if not exist out\mods mkdir out\mods
set "F=/nologo /std:c++20 /utf-8 /EHsc /O2 /MT /W4 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /DPUBLIE /LD"
if not exist "%VISE_SDK%\vise.hpp" (echo Set VISE_SDK to the directory containing vise.hpp. & exit /b 1)
if not exist out\plugins mkdir out\plugins
cl %F% src\page.cpp /Fo:build\page.obj /link /OUT:out\mods\QuickMountWheel.asi /IMPLIB:build\wheel.lib user32.lib || exit /b 1
dumpbin /nologo /exports "out\mods\QuickMountWheel.asi" | findstr /R /C:" ViceHookOnLoad$" >nul || (echo Missing ViceHookOnLoad export & exit /b 1)
cl %F% /I"%VISE_SDK%" src\cercle.cpp /Fo:build\circle.obj /link /OUT:out\plugins\QuickMountWheelCircle.asi /IMPLIB:build\circle.lib user32.lib || exit /b 1
if not exist out\6mods mkdir out\6mods
cl %F% /DMOD_MODULE=L\"QuickMountWheel.asi\" src\kerosene_link.cpp /Fo:build\link.obj /link /OUT:out\6mods\QuickMountWheelKerosene.asi /IMPLIB:build\link.lib || exit /b 1
xcopy "mods" "out\mods" /I /E /Y /Q >nul || exit /b 1
echo Ready in out
exit /b 0
