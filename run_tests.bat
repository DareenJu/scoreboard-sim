@echo off
REM Runs sim.exe on examples\* and tests\* and compares with the expected outputs.
REM Usage: run_tests.bat [path\to\sim.exe]   (default: x64\Debug\sim.exe)
setlocal enabledelayedexpansion
set SIM=%1
if "%SIM%"=="" set SIM=x64\Debug\sim.exe
if not exist "%SIM%" ( echo sim.exe not found at %SIM% & exit /b 1 )
if not exist out mkdir out
set FAIL=0
for /d %%D in (examples\* tests\*) do (
  if exist "%%D\cfg.txt" if exist "%%D\memout.txt" (
    set O=out\%%~nxD
    if not exist "!O!" mkdir "!O!"
    "%SIM%" "%%D\cfg.txt" "%%D\memin.txt" "!O!\memout.txt" "!O!\regout.txt" "!O!\traceinst.txt" "!O!\traceunit.txt"
    for %%F in (memout regout traceinst traceunit) do (
      fc /w "%%D\%%F.txt" "!O!\%%F.txt" >nul 2>&1
      if errorlevel 1 ( echo FAIL %%D %%F.txt & set FAIL=1 ) else ( echo  ok  %%D %%F.txt )
    )
  )
)
if !FAIL!==1 ( echo. & echo SOME TESTS FAILED & exit /b 1 )
echo. & echo ALL PASSED
