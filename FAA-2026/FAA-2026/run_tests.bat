@echo off
chcp 1251 > nul
echo ==================================================
echo   RUNNING FAA-2026 COMPILER TEST SUITE
echo ==================================================

for %%f in (Tests\*.txt) do (
    echo --------------------------------------------------
    echo Test: %%~nxf
    "..\Debug\FAA-2026.exe" -in:"%%f" -out:"%%~dpnf.out" -log:"%%~dpnf.log"
)

echo ==================================================
echo   ALL TESTS COMPLETED!
echo ==================================================
pause
