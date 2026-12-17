param([string]$Name,[string]$Data='source/build/self8.bin',[int]$Width=256,[int]$Groups=1)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$path="source/build/$Name.nn"
if (!(Test-Path -LiteralPath $path)){throw 'No weights'}
Copy-Item -LiteralPath $path -Destination source/weights.nn -Force
g++ source/verify.cpp -o source/build/verify.exe -O3 -std=c++20 -static -march=x86-64-v3 -mprefer-vector-width=128 "-DWIDTH=$Width" "-DKING_GROUPS=$Groups"
if ($LASTEXITCODE){throw 'Verification compile failed'}
source/build/verify.exe $Data
if ($LASTEXITCODE){throw 'Wrong network output'}
& "$PSScriptRoot/build.ps1" -Name $Name -Flags @('-DNEURAL',"-DWIDTH=$Width","-DKING_GROUPS=$Groups")
& "$PSScriptRoot/check.ps1" -Exe "source/build/$Name.exe"
$out=resources/fastchess/fastchess.exe --compliance "source/build/$Name.exe"
if(!($out -match 'Engine passed all compliance checks')){throw 'Compliance failure'}
$out | Select-Object -Last 1
