$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
& "$PSScriptRoot/build.ps1" -Name probe -Flags @('-DNEURAL','-DKING_GROUPS=4','-DTUNING')
g++ source/tune.cpp -std=c++20 -O3 -march=x86-64-v3 -static -s -o source/build/tuner.exe -Wall
if ($LASTEXITCODE){throw 'Tuner compile failed'}
