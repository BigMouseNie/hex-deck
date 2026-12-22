@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0src" || exit /b 1
set "result=1"
for %%T in (g++.exe windres.exe) do (
    where /q %%T
    if errorlevel 1 (
        echo Missing %%T. Add the MinGW-w64 bin directory to PATH.
        goto done
    )
)
if not exist "..\bin\" mkdir "..\bin"
if not exist "..\bin\" goto done

set "flags=-std=c++17 -finput-charset=UTF-8 -O2 -Wall -Wextra -static -s -municode -DUNICODE -D_UNICODE"
set "libs=..\bin\hexdeck-res.o -lgdi32 -lmsimg32 -luser32"
echo Building Hex Deck...
windres hexdeck.rc -O coff -o ..\bin\hexdeck-res.o || goto done
g++ %flags% -mwindows main.cpp %libs% -o ..\bin\HexDeck.new.exe || goto done
if /i "%~1"=="-Test" (
    g++ %flags% ..\tests\tests.cpp %libs% -o ..\bin\Tests.exe || goto done
    ..\bin\Tests.exe || goto done
)
move /y "..\bin\HexDeck.new.exe" "..\bin\HexDeck.exe" >nul || (
    echo Cannot replace bin\HexDeck.exe. Close the running copy and try again.
    goto done
)
echo Build succeeded: "%~dp0bin\HexDeck.exe"
set "result=0"
:done
popd
if not "%result%"=="0" echo Build failed.
if "%~1"=="" pause
exit /b %result%
