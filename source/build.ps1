param([string]$Name='engine',[string[]]$Flags=@())
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
g++ source/main.cpp -o "source/build/$Name.exe" -std=c++20 -O3 -DNDEBUG -flto -march=x86-64-v3 -mprefer-vector-width=128 -static -s -Wall -Wextra '-Wl,--stack,16777216' @Flags
if ($LASTEXITCODE -ne 0){throw 'Compilation failed'}

