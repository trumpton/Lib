@echo off
rem
rem extras.bat - builds the additional features of Lib that the application builds need: the patched Qt platform plugin
rem (QTBUG-148651).  dobuild.bat (release), dodebugbuild.bat (debug) and deploy.bat (release) call it.
rem
rem   extras release | debug [--clean]
rem
rem If the plugin is already in the overlay folder (AccessibleApps\overlay\<config>\platforms) it is not rebuilt or copied.
rem If it is missing, or --clean is given, it is built by build_qwindows.bat, which also copies it into the overlay folder.
rem Building needs winshell.bat to have been run in this window.  An existing plugin does not.
rem

setlocal EnableExtensions

if /i "%~1"=="release" (
  set "CFG=release"
  set "DLLNAME=qwindows.dll"
) else if /i "%~1"=="debug" (
  set "CFG=debug"
  set "DLLNAME=qwindowsd.dll"
) else goto usage

set "CLEAN="
if /i "%~2"=="--clean" set "CLEAN=1"
if not "%~2"=="" if not defined CLEAN goto usage

for %%I in ("%~dp0..") do set "AAROOT=%%~fI"
set "TARGET=%AAROOT%\overlay\%CFG%\platforms\%DLLNAME%"

if defined CLEAN goto build
if exist "%TARGET%" (
  echo Lib extras: the %CFG% plugin is already built, so it is not rebuilt or copied: %TARGET%
  exit /b 0
)
echo Lib extras: the %CFG% plugin is not built yet, so it is built now

:build
if defined CLEAN echo Lib extras: --clean, so the %CFG% plugin is rebuilt and copied
if not defined WINSHELL_OK (
  echo ERROR: winshell.bat has not been run in this window, and it is needed to build the %CFG% plugin
  exit /b 1
)
call "%~dp0qtbug148651fix\build_qwindows.bat" %CFG%
if errorlevel 1 exit /b 1
if not exist "%TARGET%" (
  echo ERROR: the %CFG% plugin was not copied to %TARGET%
  exit /b 1
)
exit /b 0

:usage
echo Usage: extras release ^| debug [--clean]
exit /b 1
