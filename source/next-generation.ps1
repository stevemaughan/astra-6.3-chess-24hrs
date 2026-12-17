param([string]$WaitFor,[int]$First,[int]$Count,[int]$Nodes,[int]$Samples,[string]$Generator)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
while (Get-Process -Name $WaitFor -ErrorAction SilentlyContinue){Start-Sleep -Seconds 5}
$start=[datetimeoffset]::Parse((Get-Content docs/start_time.txt))
if([datetimeoffset]::Now -gt $start.AddHours(23)){throw 'Too late for data generation'}
& "$PSScriptRoot/generate.ps1" $First $Count $Nodes $Samples $Generator
