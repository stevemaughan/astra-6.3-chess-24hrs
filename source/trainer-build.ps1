param([string]$Name='fit',[int]$Width=256,[int]$Groups=1)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
g++ source/fit.cpp -o "source/build/$Name.exe" -std=c++20 -static -O3 -ffast-math -march=x86-64-v3 -DNDEBUG '-Wl,--stack,16777216' -Wall "-DWIDTH=$Width" "-DKING_GROUPS=$Groups"
if ($LASTEXITCODE){throw 'Trainer build failed'}
