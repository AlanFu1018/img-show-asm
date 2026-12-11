@echo off
REM ============================================================
REM build.cmd - build (and optionally run) imgshow without opening Visual Studio
REM
REM Usage (from anywhere):
REM   scripts\build.cmd [config]                 build only
REM   scripts\build.cmd [config] run [args...]   build, then run with args
REM
REM   config = Debug (default) | TestOutput | TestImage | EnvTest
REM
REM Examples:
REM   scripts\build.cmd EnvTest run
REM   scripts\build.cmd Debug run tests\cat.png -w 80
REM
REM Finds MSBuild with vswhere, so it works with either
REM "Visual Studio 2022" or "Build Tools for Visual Studio 2022"
REM (both need the "Desktop development with C++" workload).
REM The program runs with the repo root as working directory,
REM so image paths start from tests\ just like in Visual Studio.
REM
REM Comments are English on purpose: cmd.exe reads .cmd files in the
REM console code page (Big5), so UTF-8 Chinese here could break parsing.
REM ============================================================
setlocal

set "CFG=%~1"
if "%CFG%"=="" set "CFG=Debug"

if /i "%CFG%"=="Debug"      set "EXE=imgshow"
if /i "%CFG%"=="TestOutput" set "EXE=test_output"
if /i "%CFG%"=="TestImage"  set "EXE=test_image"
if /i "%CFG%"=="EnvTest"    set "EXE=envtest"
if not defined EXE (
    echo [build] unknown config "%CFG%". Use Debug, TestOutput, TestImage or EnvTest.
    exit /b 9
)

for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "PROJ=%ROOT%\visual-studio\Image-show-asm\Image-show-asm.vcxproj"
set "OUT=%ROOT%\visual-studio\Image-show-asm\build\%CFG%\%EXE%.exe"

REM ---- find MSBuild ----
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [build] Visual Studio is not installed ^(vswhere.exe not found^).
    exit /b 9
)
set "MSBUILD="
for /f "usebackq delims=" %%M in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%M"
if not defined MSBUILD (
    echo [build] C++ build tools not found.
    echo [build] Open "Visual Studio Installer" and add the workload
    echo [build] "Desktop development with C++".
    exit /b 9
)

REM ---- build ----
echo [build] %CFG% ^(%EXE%.exe^)
REM Always Rebuild: MSBuild only tracks the .asm file, not the .inc files it
REM INCLUDEs, so an incremental build would keep running stale code.
"%MSBUILD%" "%PROJ%" -nologo -v:minimal -t:Rebuild -p:Configuration=%CFG% -p:Platform=Win32
if errorlevel 1 (
    echo [build] FAILED
    exit /b 1
)
echo [build] OK: %OUT%

if /i not "%~2"=="run" exit /b 0

REM ---- collect args after "run" (each one re-quoted) ----
set "ARGS="
:collect
if "%~3"=="" goto run
set ARGS=%ARGS% "%~3"
shift /3
goto collect

:run
echo [run] %EXE%%ARGS%
echo ------------------------------------------------------------
pushd "%ROOT%"
"%OUT%"%ARGS%
set "CODE=%ERRORLEVEL%"
popd
echo ------------------------------------------------------------
echo [run] exit code %CODE%
exit /b %CODE%
