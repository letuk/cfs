@echo off

set "vc=%~dp0..\..\tools\vc5\DEVSTUDIO\VC"
set "pdbtools=%~dp0..\..\tools\vc5\DEVSTUDIO\SHAREDIDE\BIN"
if not exist "%vc%\BIN\CL.EXE" goto missing
if not exist "%vc%\BIN\LINK.EXE" goto missing
if not exist "%pdbtools%\MSPDB50.DLL" goto missing
if not exist "%pdbtools%\MSDIS100.DLL" goto missing
if not exist "%vc%\REDIST\MSVCP50.DLL" goto missing
if not exist "%vc%\MFC\LIB\MFCS42.LIB" goto missing
if not exist "%vc%\MFC\LIB\MFC42.LIB" goto missing
if not exist "%vc%\MFC\INCLUDE\AFXWIN.H" goto missing

set "masm=%~dp0..\..\tools\masm"
if not exist "%masm%\ML.EXE" goto missing_masm
if not exist "%masm%\ML.ERR" goto missing_masm

set "PATH=%vc%\BIN;%masm%;%pdbtools%;%vc%\REDIST;%SystemRoot%\System32;%SystemRoot%"
set "INCLUDE=%vc%\INCLUDE;%vc%\MFC\INCLUDE"
set "LIB=%vc%\LIB;%vc%\MFC\LIB"
set "CL="
set "_CL_="
set "LINK="

if not exist "%vc%\BIN\NMAKE.EXE" goto missing
exit /b 0

:missing_masm
echo MASM 6.11 is missing. See docs/toolchain.md. 1>&2
exit /b 1

:missing
echo Visual C++ 5.0 is missing. See docs/toolchain.md. 1>&2
exit /b 1
