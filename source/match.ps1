param(
    [Parameter(Mandatory)][string]$Name,
    [Parameter(Mandatory)][string]$Engine,
    [Parameter(Mandatory)][string]$Opponent,
    [int]$Rounds=100,[string]$TC='1+0.02',[int]$Cores=6,[int]$Hash=32,
    [int]$Seed=0,[switch]$Background,[string]$Extra=''
)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
if ($Cores -gt 14 -or $Cores -lt 1){throw 'Invalid concurrency'}
function Get-EnginePath([string]$Label){
    if($Label -eq 'final'){return 'final/Astra63chess24hrs.exe'}
    if($Label -eq 'koivisto'){return 'resources/engines/Koivisto_8.0-x64-windows-avx2.exe'}
    if($Label -match '^stash([0-9]+)$'){
        return (Get-ChildItem "resources/engines/stash-$($Matches[1]).*.exe" | ForEach-Object {"resources/engines/$($_.Name)"})
    }
    return "source/build/$Label.exe"
}
$mine=Get-EnginePath $Engine
$other=Get-EnginePath $Opponent
if (!(Test-Path -LiteralPath $mine) -or !(Test-Path -LiteralPath $other)){throw 'Missing engine'}
$base="source/tests/$Name"
if((Test-Path "$base.log") -or (Test-Path "$base.pgn")){throw 'Duplicate test name'}
Get-Date -Format o
$flags="-engine cmd=$mine name=$Engine -engine cmd=$other name=$Opponent -each tc=$TC option.Hash=$Hash -openings file=resources/fastchess/UHO.pgn format=pgn order=random plies=16 -rounds $Rounds -repeat -concurrency $Cores -ratinginterval 20 -recover -pgnout file=$base.pgn -config outname=source/build/$Name.json $Extra"
if($Seed){$flags+=" -srand $Seed"}
$p=Start-Process -FilePath resources/fastchess/fastchess.exe -WindowStyle Hidden -PassThru -ArgumentList $flags -RedirectStandardOutput "$base.log" -RedirectStandardError "$base.err.log"
Write-Output "$Name PID $($p.Id)"
if(!$Background){
    $p.WaitForExit()
    Get-Content "$base.log" -Tail 12
    $finished=(Select-String -Path "$base.log" -Pattern '^Finished game ').Count
    if($finished -ne 2*$Rounds -or !(Select-String -Path "$base.log" -Pattern '^Finished match')){throw 'Match incomplete'}
    if(Select-String -Path "$base.log" -Pattern 'disconnect|forfeit|illegal|overrun|Timeouts: [1-9]|Crashed: [1-9]'){throw 'Reliability error'}
}
