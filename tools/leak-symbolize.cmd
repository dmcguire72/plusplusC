:: ++C Runtime Library
:: Licensed under the MIT License

@echo off
setlocal EnableExtensions DisableDelayedExpansion

if "%~1"=="" goto usage

if not exist "%~f1" (
    echo %~nx0: executable not found: "%~1" 1>&2
    exit /b 2
)

where.exe pwsh >nul 2>&1
if errorlevel 1 (
    echo %~nx0: need pwsh 1>&2
    exit /b 2
)

where.exe llvm-symbolizer >nul 2>&1
if errorlevel 1 (
    echo %~nx0: need llvm-symbolizer 1>&2
    exit /b 2
)

for %%I in ("%~f1") do set "SYMS_EXE=%%~fI"

set "SYMS_PDB="
if not "%~2"=="" (
    if not exist "%~f2" (
        echo %~nx0: PDB not found: "%~2" 1>&2
        exit /b 2
    )
    for %%I in ("%~f2") do set "SYMS_PDB=%%~fI"
)

set "SYMS_BACKEND=%~dp0leak-symbolizer\leak-symbolize-backend.ps1"

if not exist "%SYMS_BACKEND%" (
    echo %~nx0: backend not found: "%SYMS_BACKEND%" 1>&2
    exit /b 2
)

pwsh -NoLogo -NoProfile -NonInteractive -File "%SYMS_BACKEND%"

exit /b %errorlevel%

:usage
echo usage: %~nx0 ^<executable^> [pdb] ^< report 1>&2
exit /b 2
