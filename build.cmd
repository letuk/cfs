@echo off
setlocal
set "vc=%~dp0tools\vc5\DEVSTUDIO\VC"
set "pdbtools=%~dp0tools\vc5\DEVSTUDIO\SHAREDIDE\BIN"
if not exist "%vc%\BIN\CL.EXE" goto missing
if not exist "%pdbtools%\MSPDB50.DLL" goto missing
if not exist "%pdbtools%\MSDIS100.DLL" goto missing
if not exist "%vc%\REDIST\MSVCP50.DLL" goto missing

set "PATH=%vc%\BIN;%pdbtools%;%vc%\REDIST;%SystemRoot%\System32;%SystemRoot%"
set "INCLUDE=%vc%\INCLUDE"
set "LIB=%vc%\LIB"
set "CL="
set "_CL_="
set "LINK="

if not exist "%~dp0build" mkdir "%~dp0build"
pushd "%~dp0build" || exit /b 1
"%vc%\BIN\CL.EXE" /nologo /W3 /O2 /MD /Z7 /c /Foentry.obj "%~dp0src\entry.cpp" || goto failed
"%vc%\BIN\LINK.EXE" /nologo /machine:i386 /subsystem:windows,4.0 /base:0x400000 /incremental:no /opt:ref /debug /pdb:COMBATFS.pdb /map:COMBATFS.map /out:COMBATFS.EXE entry.obj kernel32.lib || goto failed
if not exist COMBATFS.EXE goto failed
if not exist COMBATFS.pdb goto failed
popd
exit /b 0

:failed
popd
exit /b 1

:missing
echo Visual C++ 5.0 is missing. See README.md for extraction instructions. 1>&2
exit /b 1
