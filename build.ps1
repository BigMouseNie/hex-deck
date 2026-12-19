param([switch]$Test)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot "src")
try {
    New-Item -ItemType Directory -Force ..\bin | Out-Null
    windres hexdeck.rc -O coff -o ..\bin\hexdeck-res.o
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    $flags = @('-std=c++17','-finput-charset=UTF-8','-Os','-Wall','-Wextra','-Werror','-static','-s','-municode','-DUNICODE','-D_UNICODE')
    g++ @flags -mwindows main.cpp ..\bin\hexdeck-res.o -lgdi32 -lmsimg32 -luser32 -o ..\bin\HexDeck.exe
    if ($LASTEXITCODE) { throw 'Native build failed' }
    if ($Test) {
        g++ @flags ..\tests\tests.cpp ..\bin\hexdeck-res.o -lgdi32 -lmsimg32 -luser32 -o ..\bin\Tests.exe
        if ($LASTEXITCODE) { throw 'Test compilation failed' }
        & ..\bin\Tests.exe
        if ($LASTEXITCODE) { throw 'Native tests failed' }
    }
} finally {
    Pop-Location
}
