param([string]$Name='release',[switch]$Verify,[switch]$Install)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
if($Name -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a simple build name'}
if((Get-Item -LiteralPath source/weights.nn).Length -ne 1581632){throw 'Expected the four-group 256-unit model'}
$exe="source/build/$Name.exe"
& "$PSScriptRoot/build.ps1" -Name $Name -Flags @('-DNEURAL','-DWIDTH=256','-DKING_GROUPS=4')
$imports=@(objdump -p $exe | Select-String 'DLL Name:' | ForEach-Object {($_.Line -split 'DLL Name:')[1].Trim()})
if($LASTEXITCODE -or !$imports.Count){throw 'Failed to check imports'}
$imports
foreach($dll in $imports){
    if(!(Test-Path -LiteralPath (Join-Path "$env:SystemRoot/System32" $dll))){throw "External dependency $dll"}
}
if($Verify -or $Install){
    & "$PSScriptRoot/check.ps1" -Exe $exe
    & "$PSScriptRoot/latency.ps1" -Exe $exe
    $out=resources/fastchess/fastchess.exe --compliance $exe
    if(!($out -match 'Engine passed all compliance checks')){throw 'Fastchess compliance failed'}
    $out | Select-Object -Last 1
}
if($Install){
    New-Item -ItemType Directory -Force -Path final | Out-Null
    Copy-Item -LiteralPath $exe -Destination final/Astra63chess24hrs.exe -Force
    if((Get-FileHash $exe).Hash -ne (Get-FileHash final/Astra63chess24hrs.exe).Hash){throw 'Install mismatch'}
}
Get-FileHash $exe
Get-Date -Format o
