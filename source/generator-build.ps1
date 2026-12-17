param([string]$Name,[switch]$Neural,[int]$Width=256,[int]$Groups=1)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$flags=@("-DWIDTH=$Width","-DKING_GROUPS=$Groups")
if($Neural){$flags+='-DNEURAL'}
g++ source/generate.cpp -o "source/build/$Name.exe" -std=c++20 -O3 -DNDEBUG -flto -march=x86-64-v3 -mprefer-vector-width=128 -static -s -Wall -Wextra '-Wl,--stack,16777216' @flags
if ($LASTEXITCODE -ne 0){throw 'Compilation failed'}
