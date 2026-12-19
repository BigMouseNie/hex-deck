[CmdletBinding()]
param([switch]$Test)

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $framework = Join-Path $env:windir 'Microsoft.NET\Framework64\v4.0.30319'
    $compiler = Join-Path $framework 'csc.exe'
    if (-not (Test-Path $compiler)) { throw 'Install .NET Framework 4.8 on 64-bit Windows.' }
    New-Item -ItemType Directory -Force -Path bin | Out-Null
    $options = @('/nologo', '/optimize+', '/warnaserror+', '/reference:System.Xaml.dll')
    foreach ($assembly in 'PresentationCore', 'PresentationFramework', 'WindowsBase') {
        $options += "/reference:$framework\WPF\$assembly.dll"
    }
    & $compiler @options /target:winexe /out:bin\HexDeck.exe /win32icon:assets\HexDeck.ico /win32manifest:src\app.manifest 'src\*.cs'
    if ($LASTEXITCODE) { throw 'Application build failed.' }
    if ($Test) {
        & $compiler @options /target:exe /main:HexDeck.Tests /out:bin\Tests.exe 'src\*.cs' 'tests\*.cs'
        if ($LASTEXITCODE) { throw 'Test build failed.' }
        & .\bin\Tests.exe
        if ($LASTEXITCODE) { throw 'Tests failed.' }
    }
} finally {
    Pop-Location
}
