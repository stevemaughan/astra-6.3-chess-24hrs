param([string]$Name,[int]$First,[int]$Last,[int]$Cap,[int]$Epochs,[string]$Rate,[string]$Mix,[int]$Seed,[int]$Threads=4,[string]$Resume='-',[string]$Fitter='fit',[int]$Width=256,[string]$Validation='source/build/self8.bin',[int]$Groups=1)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
& "source/build/$Fitter.exe" $First $Last $Cap $Epochs $Threads $Rate "source/build/$Name" $Seed $Resume $Mix
if ($LASTEXITCODE){throw "Fit failed $LASTEXITCODE"}
Get-Date -Format o
& "$PSScriptRoot/network.ps1" -Name $Name -Data $Validation -Width $Width -Groups $Groups
Get-Date -Format o
