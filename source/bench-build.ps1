param([string]$Name,[int]$Width=256)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
g++ source/bench.cpp -o "source/build/$Name.exe" -std=c++20 -O3 -DNDEBUG -flto -march=x86-64-v3 -mprefer-vector-width=128 -static -s -Wall -Wextra '-Wl,--stack,16777216' -DNEURAL "-DWIDTH=$Width"
if($LASTEXITCODE){throw 'Compile failed'}
