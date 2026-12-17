param([string]$Name,[string]$Opponent,[int]$Rounds=100,[string]$TC='1+0.02',[int]$Cores=6,[int]$Hash=32,[int]$WaitFor=0,[string]$Flags='-DNDEBUG',[string]$Tag='')
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
if ($Flags -eq 'neural'){$Flags='-DNEURAL'}
if ($Flags -eq 'king'){$Flags='-DNEURAL,-DKING_GROUPS=4'}
& "$PSScriptRoot/build.ps1" -Name $Name -Flags ($Flags -split ',')
if (($Flags -match 'NEURAL') -and (Get-Item "source/build/$Name.exe").Length -lt (1100000+(Get-Item source/weights.nn).Length)){throw 'Neural weights not linked'}
if($WaitFor -gt 0){
    while(Get-Process -Id $WaitFor -ErrorAction SilentlyContinue){Start-Sleep -Seconds 2}
}
Get-Date -Format o
& "$PSScriptRoot/check.ps1" -Exe "source/build/$Name.exe"
$out=resources/fastchess/fastchess.exe --compliance "source/build/$Name.exe"
if(!($out -match 'Engine passed all compliance checks')){throw 'Compliance failure'}
$out | Select-Object -Last 1
& "$PSScriptRoot/match.ps1" -Name "$($Name)_$Opponent$Tag" -Engine $Name -Opponent $Opponent -Rounds $Rounds -TC $TC -Cores $Cores -Hash $Hash
Get-Date -Format o
