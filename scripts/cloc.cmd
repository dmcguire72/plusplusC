:: ++C Runtime Library
:: Licensed under the MIT License

@echo off
setlocal EnableExtensions DisableDelayedExpansion

if not defined CLOC set "CLOC=cloc"

set "exclude_dirs=build,build-cov,out"
set "args="

:parse
if [%1]==[] goto run

if /i "%~1"=="--exclude-dir" goto exclude_next

set "arg=%~1"
if /i "%arg:~0,14%"=="--exclude-dir=" goto exclude_equals

set args=%args% %1
shift
goto parse

:exclude_next
if [%2]==[] goto missing_exclude

set "exclude_dirs=%exclude_dirs%,%~2"
shift
shift
goto parse

:exclude_equals
set "dirs=%arg:~14%"
set "dirs=%dirs:"=%"
set "exclude_dirs=%exclude_dirs%,%dirs%"
shift
goto parse

:missing_exclude
set args=%args% %1
shift
goto parse

:run
"%CLOC%" %args% "--exclude-dir=%exclude_dirs%" ^
    "--force-lang=C,ppc" ^
    "--force-lang=C/C++ Header,pph" ^
    "--force-lang=make,uefi" ^
    "--force-lang=make,mk" ^
    "--force-lang=C,inl"