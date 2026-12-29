@echo off
setlocal
cd /d "%~dp0" || exit /b 1
for %%F in (build build\test build\tmp dist\mods) do if not exist "%%F" mkdir "%%F" || exit /b 1
set "TEMP=%CD%\build\tmp"
set "TMP=%TEMP%"
set "DEV="
for /f "tokens=*" %%I in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "DEV=%%I"
if not defined DEV (
    echo Install the Visual Studio C++ x64 build tools and Windows SDK.
    exit /b 1
)
call "%DEV%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "CXX=/nologo /std:c++20 /utf-8 /permissive- /W4 /WX /O2 /MT /EHsc /guard:cf /Isrc /Fobuild\"
set "LINKOPT=/INCREMENTAL:NO /DYNAMICBASE /NXCOMPAT /GUARD:CF /OPT:REF /OPT:ICF /Brepro"
python -I -B tools\catalogs.py || exit /b 1
rc.exe /nologo /fo build\version.res src\version.rc || exit /b 1
lib /nologo /machine:x64 /def:src\vicehook.def /out:build\host_api.lib || exit /b 1
cl %CXX% /LD src\plugin.cpp build\host_api.lib build\version.res user32.lib /link /OUT:build\TradeIn.asi %LINKOPT% || exit /b 1
cl %CXX% /LD tests\mock.cpp /link /OUT:build\test\ViceHook.dll /IMPLIB:build\mock.lib %LINKOPT% || exit /b 1
cl %CXX% tests\test.cpp build\mock.lib user32.lib /Fe:build\test\tests.exe /link %LINKOPT% || exit /b 1
cl %CXX% tests\locales.cpp user32.lib /Fe:build\test\locales.exe /link %LINKOPT% || exit /b 1
copy /Y build\TradeIn.asi build\test\TradeIn.asi >nul || exit /b 1
copy /Y TradeIn.ini build\test\TradeIn.ini >nul || exit /b 1
pushd build\test || exit /b 1
tests.exe && tests.exe --fallback
set "RESULT=%ERRORLEVEL%"
popd
if not "%RESULT%"=="0" exit /b %RESULT%
python -I -B tools\prices_report.py || exit /b 1
python -I -B tools\catalogs.py --stage || exit /b 1
copy /Y TradeIn.ini dist\mods\TradeIn.ini >nul || exit /b 1
build\test\locales.exe || exit /b 1
copy /Y build\TradeIn.asi dist\mods\TradeIn.asi >nul || exit /b 1
python -I -B tools\release.py || exit /b 1
echo TradeIn ready in dist\mods and dist\release.
exit /b 0
