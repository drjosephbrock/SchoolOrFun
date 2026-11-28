# Builds SchoolOrFun. Usage:  ./build.ps1            (build)
#                             ./build.ps1 -Run       (build and launch)
#                             ./build.ps1 -Test      (build and run tests)
param([switch]$Run, [switch]$Test, [string]$Config = "Release")
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot

# Use globally installed tools if present, else the portable copies in .tools/
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User') + ';' + $env:Path
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    $cm = Get-ChildItem "$root/.tools" -Directory -Filter "cmake-*" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($cm) { $env:Path = "$($cm.FullName)\bin;$env:Path" }
}
if (-not (Get-Command ninja -ErrorAction SilentlyContinue) -and (Test-Path "$root/.tools/ninja.exe")) {
    $env:Path = "$root\.tools;$env:Path"
}

$build = "$root/build"
if (-not (Test-Path "$build/build.ninja")) {
    cmake -S $root -B $build -G Ninja -DCMAKE_BUILD_TYPE=$Config -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
cmake --build $build
if ($LASTEXITCODE) { exit $LASTEXITCODE }

if ($Test) { & "$build/school_tests.exe" "$root/assets"; exit $LASTEXITCODE }
if ($Run) { Start-Process "$build/SchoolOrFun.exe" -WorkingDirectory $build }
