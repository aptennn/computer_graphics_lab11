param([string]$ClionHome)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $projectRoot

if (-not $ClionHome) {
    $installation = Get-ChildItem -LiteralPath "$env:ProgramFiles/JetBrains" -Directory |
        Where-Object Name -Like 'CLion*' |
        Sort-Object Name -Descending |
        Select-Object -First 1
    if (-not $installation) { throw 'CLion not found. Pass -ClionHome.' }
    $ClionHome = $installation.FullName
}

$mingw = Join-Path $ClionHome 'bin/mingw/bin'
$cmake = Join-Path $ClionHome 'plugins/cmake/bin/cmake/win/x64/bin'
$ninja = Join-Path $ClionHome 'bin/ninja/win/x64'
foreach ($required in @("$mingw/g++.exe", "$cmake/cmake.exe", "$ninja/ninja.exe")) {
    if (-not (Test-Path -LiteralPath $required)) { throw "Not found: $required" }
}
$env:PATH = "$mingw;$cmake;$ninja;$env:PATH"
$env:VCPKG_DEFAULT_BINARY_CACHE = Join-Path $projectRoot '.deps/binary-cache'
New-Item -ItemType Directory -Force $env:VCPKG_DEFAULT_BINARY_CACHE | Out-Null

if (-not (Test-Path -LiteralPath '.deps/vcpkg/.git')) {
    git clone https://github.com/microsoft/vcpkg.git .deps/vcpkg
    if ($LASTEXITCODE -ne 0) { throw 'Cannot clone vcpkg.' }
}
if (-not (Test-Path -LiteralPath '.deps/vcpkg/vcpkg.exe')) {
    & ./.deps/vcpkg/bootstrap-vcpkg.bat -disableMetrics
    if ($LASTEXITCODE -ne 0) { throw 'Cannot bootstrap vcpkg.' }
}
& ./.deps/vcpkg/vcpkg.exe install --triplet x64-mingw-dynamic --host-triplet x64-mingw-dynamic --disable-metrics
if ($LASTEXITCODE -ne 0) { throw 'Dependency installation failed.' }

Write-Host 'Dependencies installed. In CLion: MinGW toolchain -> Reload CMake Project -> Run lab11_graphics.'
