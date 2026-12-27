@echo off
cd /d "%~dp0.."
cmake -B build -A x64 || goto :error
cmake --build build --config Release --parallel || goto :error
ctest --test-dir build -C Release --output-on-failure || goto :error
echo.
echo LISTO: build\DragonToBack_artefacts\Release\VST3\Dragon To Back.vst3
pause
exit /b 0
:error
echo ERROR: revisa el primer mensaje de error de arriba.
pause
exit /b 1
