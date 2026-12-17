$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
while (Get-Process -Id 33504 -ErrorAction SilentlyContinue) { Start-Sleep -Seconds 3 }
Get-Date -Format o
& "$PSScriptRoot/check.ps1"
Get-Date -Format o
source/build/fit.exe 1 7 125000 12 4 0.0028 source/build/net1 2312
if ($LASTEXITCODE){throw "Fit failed $LASTEXITCODE"}
Get-Date -Format o
& "$PSScriptRoot/network.ps1" net1
Get-Date -Format o
