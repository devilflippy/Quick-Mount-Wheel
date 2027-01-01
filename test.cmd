@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /DPUBLIE /Isrc tests\test.cpp /Fo:build\tests.obj /Fe:build\tests.exe /link user32.lib || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Isrc tests\controller_test.cpp /Fo:build\controller_test.obj /Fe:build\controller_test.exe /link user32.lib || exit /b 1
build\controller_test.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Isrc tests\wheel_controller_test.cpp /Fo:build\wheel_controller_test.obj /Fe:build\wheel_controller_test.exe /link user32.lib || exit /b 1
build\wheel_controller_test.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /WX /DNOMINMAX /Isrc tests\modfiles_test.cpp /Fo:build\modfiles_test.obj /Fe:build\modfiles_test.exe /link user32.lib || exit /b 1
build\modfiles_test.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /DPUBLIE /Isrc tests\dissimulation_test.cpp /Fo:build\dissimulation_test.obj /Fe:build\dissimulation_test.exe /link user32.lib || exit /b 1
build\dissimulation_test.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /WX /DNOMINMAX /Isrc tests\proche_test.cpp /Fo:build\proche_test.obj /Fe:build\proche_test.exe || exit /b 1
build\proche_test.exe || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Isrc tests\settings_test.cpp /Fo:build\settings_test.obj /Fe:build\settings_test.exe /link user32.lib || exit /b 1
build\settings_test.exe || exit /b 1
cd build
tests.exe || exit /b 1
exit /b 0
