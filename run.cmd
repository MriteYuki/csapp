@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Double-click for the first lesson, or drop a single .cpp file here.
rem --pack file.cpp creates a standalone x64 executable beside its source.
set "mode=interactive"
if /i "%~1"=="--build" set "mode=build"
if /i "%~1"=="--run" set "mode=run"
if /i "%~1"=="--pack" set "mode=pack"
if "%mode%"=="interactive" (
    if not "%~2"=="" goto bad_source
    set "src=%~f1"
    if "%~1"=="" set "src=%~dp0chapter01\01_friendly_fire.cpp"
) else (
    if not "%~3"=="" goto bad_source
    rem VS Code passes the path as data, outside the cmd.exe command line.
    set "src=%CSAPP_SOURCE%"
    if not "%~2"=="" set "src=%~f2"
)

if not defined src goto bad_source
if not exist "%src%" goto bad_source
for %%F in ("%src%") do (
    if /i not "%%~xF"==".cpp" goto bad_source
    set "folder=%%~dpF"
    set "name=%%~nF"
)

set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere%" goto no_compiler
set "vsroot="
for /f "usebackq delims=" %%V in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vsroot=%%V"
if not defined vsroot goto no_compiler
call "%vsroot%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto no_compiler

pushd "%folder%" || goto bad_source
if not exist ".build\" mkdir ".build"
set "console=%~dp0tools\lesson_console.cpp"
rem Use an optimized build for *_bench.cpp except when debugging with F5.
set "opt=/Od"
if /i "%name:~-6%"=="_bench" if not "%mode%"=="build" set "opt=/O2 /DCSAPP_OPTIMIZED"
if "%mode%"=="pack" goto pack
:compile
echo.
echo Building "%name%.cpp" ...
cl.exe /nologo /std:c++17 /EHsc /utf-8 /W4 %opt% /Z7 /FC /Fo.build\ /Fe".build\%name%.exe" "%src%" "%console%" /link /DEBUG:FULL /INCREMENTAL:NO
set "rc=%errorlevel%"
if not "%rc%"=="0" goto finished
if "%mode%"=="build" goto finished
echo.
".build\%name%.exe"
set "rc=%errorlevel%"
echo.
echo Exit code %rc%
goto finished

:pack
rem /MT links the C++ runtime into the executable. No IDE is needed to run it.
cl.exe /nologo /std:c++17 /EHsc /utf-8 /W4 %opt% /MT /DCSAPP_STANDALONE /Fo.build\ /Fe"%name%.exe" "%src%" "%console%" /link /INCREMENTAL:NO /OPT:REF
set "rc=%errorlevel%"
if "%rc%"=="0" echo Ready: "%folder%%name%.exe"

:finished
if "%mode%"=="interactive" (
    choice /c RQ /n /m "[R] Rebuild and run    [Q] Quit   "
    if not errorlevel 2 if errorlevel 1 goto compile
)
popd
exit /b %rc%

:bad_source
echo Open or drop one saved .cpp file at a time.
goto failed

:no_compiler
echo Cannot find the Visual Studio x64 C++ build tools.
:failed
if "%mode%"=="interactive" pause
exit /b 1
