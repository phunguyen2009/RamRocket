param(
    [switch]$KeepCache
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $root 'build'

cmake -S $root -B $buildDir -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

cmake --build $buildDir --config Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

ctest --test-dir $buildDir -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$exePath = Join-Path $buildDir 'RamRocket.exe'
if (-not (Test-Path $exePath)) {
    $exePath = Join-Path $buildDir 'Release\RamRocket.exe'
}

Copy-Item -Path $exePath -Destination (Join-Path $root 'RamRocket.exe') -Force
Write-Host "Built: $(Join-Path $root 'RamRocket.exe')"

if (-not $KeepCache) {
    Remove-Item -Path $buildDir -Recurse -Force
    Write-Host "Cleaned build cache: $buildDir"
}
