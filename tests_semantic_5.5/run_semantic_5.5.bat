@echo off
cd /d "%~dp0"
setlocal enabledelayedexpansion

set "EXE=..\FAA-2026\Release\FAA-2026.exe"
if not exist "%EXE%" set "EXE=..\x64\Debug\FAA-2026.exe"
if not exist "%EXE%" set "EXE=..\Debug\FAA-2026.exe"

if not exist "%EXE%" (
    echo Error: FAA-2026.exe not found
    pause
    exit /b 1
)

if not exist "logs" mkdir "logs"
if not exist "out" mkdir "out"

set /a total=0
set /a passed=0
set /a failed=0

for %%F in (*.txt) do (
    set /a total+=1
    set "name=%%~nF"
    set "code=!name:~4,3!"

    if exist "logs\!name!.log" del /q "logs\!name!.log"
    if exist "out\!name!.out" del /q "out\!name!.out"

    "%EXE%" -in:%%F -log:logs\!name!.log -out:out\!name!.out > nul 2>&1

    findstr /c:"!code!:" "logs\!name!.log" > nul 2>&1
    if !errorlevel! equ 0 (
        set /a passed+=1
        echo [PASS] %%F ^| Expected: Error !code! ^| Actual: Error !code!
    ) else (
        set /a failed+=1
        echo [FAIL] %%F ^| Expected: Error !code! ^| Actual: Other/OK
    )
)

echo.
echo Total: !total!, Passed: !passed!, Failed: !failed!
pause
