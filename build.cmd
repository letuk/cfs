@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not "%~2"=="" goto usage
if /i "%~1"=="clean" goto clean
if /i "%~1"=="rebuild" call :clean
if /i "%~1"=="rebuild" if errorlevel 1 exit /b 1
call scripts\build\environment.cmd || exit /b 1
if /i "%~1"=="SIM1" goto sim
if /i "%~1"=="MAIN" goto main
if /i "%~1"=="MAIN_reference" goto main_reference
if /i "%~1"=="FE" goto fe
if /i "%~1"=="FE_reference" goto reference
if /i "%~1"=="NUMERIC" goto numeric
if /i "%~1"=="NUMERIC_reference" goto numeric_reference
if /i "%~1"=="FLIGHT" goto flight
if /i "%~1"=="UTIL" goto util
if /i "%~1"=="UTIL_reference" goto util_reference
if /i "%~1"=="BOOSTER" goto booster
if /i "%~1"=="CHAIN" goto chain
if /i "%~1"=="WINMSG" goto winmsg
if /i "%~1"=="ACONTAIN" goto acontain
if /i "%~1"=="ADVDRV" goto advdrv
if /i "%~1"=="ANALYSIS" goto analysis
if /i "%~1"=="ANALYSIS_reference" goto analysis_reference
if /i "%~1"=="BGL_EDIT" goto bgl_edit
if /i "%~1"=="FACILITIES" goto facilities
if /i "%~1"=="SYM_MAPPER" goto sym_mapper
if /i "%~1"=="SYM_MAPPER_reference" goto sym_mapper_reference
if /i "%~1"=="GLOBAL" goto global
if /i "%~1"=="LANDME" goto landme
if /i "%~1"=="LANDME_reference" goto landme_reference
if /i "%~1"=="SLEW" goto slew
if /i "%~1"=="SLEW_reference" goto slew_reference
if /i "%~1"=="REALITY" goto reality
if /i "%~1"=="REALITY_reference" goto reality_reference
if /i "%~1"=="WEATHERM" goto weatherm
if /i "%~1"=="WEATHERM_reference" goto weatherm_reference
if /i "%~1"=="BF109E" goto bf109e
if /i "%~1"=="FW190A" goto fw190a
if /i "%~1"=="P47D" goto p47d
if /i "%~1"=="P51D" goto p51d
if /i "%~1"=="COMBATFS" goto exe
if not "%~1"=="" if /i not "%~1"=="rebuild" goto usage
:exe
call :module COMBATFS COMBATFS.EXE || exit /b 1
if /i "%~1"=="COMBATFS" exit /b 0
:sim
call :module SIM1 SIM1.sim || exit /b 1
if /i "%~1"=="SIM1" exit /b 0
:main
call :module MAIN MAIN.DLL || exit /b 1
if /i "%~1"=="MAIN" exit /b 0
:main_reference
call :module MAIN_reference MAIN.DLL || exit /b 1
if /i "%~1"=="MAIN_reference" exit /b 0
:fe
call :module FE FE.DLL || exit /b 1
if /i "%~1"=="FE" exit /b 0
:reference
call :module FE_reference FE.DLL || exit /b 1
if /i "%~1"=="FE_reference" exit /b 0
:numeric
call :module NUMERIC NUMERIC.DLL || exit /b 1
if /i "%~1"=="NUMERIC" exit /b 0
:numeric_reference
call :module NUMERIC_reference NUMERIC.DLL || exit /b 1
if /i "%~1"=="NUMERIC_reference" exit /b 0
:flight
call :module FLIGHT FLIGHT.DLL || exit /b 1
if /i "%~1"=="FLIGHT" exit /b 0
:util
call :module UTIL UTIL.DLL || exit /b 1
if /i "%~1"=="UTIL" exit /b 0
:util_reference
call :module UTIL_reference UTIL.DLL || exit /b 1
if /i "%~1"=="UTIL_reference" exit /b 0
:booster
call :module BOOSTER BOOSTER.DLL || exit /b 1
if /i "%~1"=="BOOSTER" exit /b 0
:chain
call :module CHAIN CHAIN.DLL || exit /b 1
if /i "%~1"=="CHAIN" exit /b 0
:winmsg
call :module WINMSG WINMSG.DLL || exit /b 1
if /i "%~1"=="WINMSG" exit /b 0
:acontain
call :module ACONTAIN ACONTAIN.DLL || exit /b 1
if /i "%~1"=="ACONTAIN" exit /b 0
:advdrv
call :module ADVDRV ADVDRV.DLL || exit /b 1
if /i "%~1"=="ADVDRV" exit /b 0
:analysis
call :module ANALYSIS ANALYSIS.DLL || exit /b 1
if /i "%~1"=="ANALYSIS" exit /b 0
:analysis_reference
call :module ANALYSIS_reference ANALYSIS.DLL || exit /b 1
if /i "%~1"=="ANALYSIS_reference" exit /b 0
:bgl_edit
call :module BGL_EDIT BGL_EDIT.DLL || exit /b 1
if /i "%~1"=="BGL_EDIT" exit /b 0
:facilities
call :module FACILITIES FACILITIES.DLL || exit /b 1
if /i "%~1"=="FACILITIES" exit /b 0
:sym_mapper
call :module SYM_MAPPER SYM_MAPPER.DLL || exit /b 1
if /i "%~1"=="SYM_MAPPER" exit /b 0
:sym_mapper_reference
call :module SYM_MAPPER_reference SYM_MAPPER.DLL || exit /b 1
if /i "%~1"=="SYM_MAPPER_reference" exit /b 0
:global
call :module GLOBAL GLOBAL.DLL || exit /b 1
if /i "%~1"=="GLOBAL" exit /b 0
:landme
call :module LANDME LANDME.DLL || exit /b 1
if /i "%~1"=="LANDME" exit /b 0
:landme_reference
call :module LANDME_reference LANDME.DLL || exit /b 1
if /i "%~1"=="LANDME_reference" exit /b 0
:slew
call :module SLEW SLEW.DLL || exit /b 1
if /i "%~1"=="SLEW" exit /b 0
:slew_reference
call :module SLEW_reference SLEW.DLL || exit /b 1
if /i "%~1"=="SLEW_reference" exit /b 0
:reality
call :module REALITY REALITY.DLL || exit /b 1
if /i "%~1"=="REALITY" exit /b 0
:reality_reference
call :module REALITY_reference REALITY.DLL || exit /b 1
if /i "%~1"=="REALITY_reference" exit /b 0
:weatherm
call :module WEATHERM WEATHERM.DLL || exit /b 1
if /i "%~1"=="WEATHERM" exit /b 0
:weatherm_reference
call :module WEATHERM_reference WEATHERM.DLL || exit /b 1
if /i "%~1"=="WEATHERM_reference" exit /b 0
:bf109e
call :module BF109E BF109e.gau || exit /b 1
if /i "%~1"=="BF109E" exit /b 0
:fw190a
call :module FW190A FW190a.gau || exit /b 1
if /i "%~1"=="FW190A" exit /b 0
:p47d
call :module P47D P47d.gau || exit /b 1
if /i "%~1"=="P47D" exit /b 0
:p51d
call :module P51D P51d.gau || exit /b 1
exit /b 0

:module
if not exist "build\%1" mkdir "build\%1"
pushd "build\%1" || exit /b 1
"..\..\.venv\Scripts\python.exe" ..\..\scripts\build\dependencies.py %1 || goto failed
set "force="
if not exist %1.pdb set "force=/A"
if not exist %1.map set "force=/A"
nmake /nologo %force% /f ..\..\scripts\build\%1.mak || goto failed
if not exist %2 goto failed
if not exist %1.pdb goto failed
popd
exit /b 0
:failed
popd
exit /b 1

:clean
set "shell=powershell.exe"
where pwsh.exe >nul 2>nul && set "shell=pwsh.exe"
%shell% -NoProfile -File "%~dp0scripts\build\clean.ps1"
exit /b %errorlevel%

:usage
echo Usage: build.cmd [COMBATFS^|SIM1^|MAIN^|MAIN_reference^|FE^|FE_reference^|NUMERIC^|NUMERIC_reference^|FLIGHT^|UTIL^|UTIL_reference^|BOOSTER^|CHAIN^|WINMSG^|ACONTAIN^|ADVDRV^|ANALYSIS^|ANALYSIS_reference^|BGL_EDIT^|FACILITIES^|SYM_MAPPER^|SYM_MAPPER_reference^|GLOBAL^|LANDME^|LANDME_reference^|SLEW^|SLEW_reference^|REALITY^|REALITY_reference^|WEATHERM^|WEATHERM_reference^|BF109E^|FW190A^|P47D^|P51D^|clean^|rebuild] 1>&2
exit /b 1
