# UMDH provera curenja memorije servera.
#
# Pokretanje: PowerShell kao administrator, iz foldera testiranje\skripte:
#   .\umdh.ps1
# Treba: Debugging Tools for Windows (deo Windows SDK-a) i Release build resenja (x64).
#
# Tok:
#   1. gflags ukljuci +ust za Server.exe (beleze se stack trace-ovi alokacija).
#   2. Server se pokrene i posle starta se snimi heap (snimak 1).
#   3. Ciklus opterecenja: 10 operatera i 50 RTU-ova (10.000 merenja/s), pa svi odu; snimak 2.
#   4. Jos jedan isti ciklus; snimak 3.
#   5. UMDH uporedi snimke 1-2 i 2-3. Posle ciklusa, kada su svi klijenti otisli, heap ne sme da raste:
#      razlika 2-3 mora biti oko 0 (razlika 1-2 moze imati jednokratne alokacije sistema, npr. WinSock).
#   6. Server se ugasi tasterom q u njegovom prozoru (sa -AutoGasenje skript ga pritisne sam, preko
#      pritisni_taster.py); skript proveri izlazni kod i iskljuci +ust. Ceo ispis ide i u umdh_log.txt.

param(
    [string]$Bin       = "$PSScriptRoot\..\..\IKP_tim30\x64\Release",
    [string]$ServerDir = "$PSScriptRoot\..\..\IKP_tim30\Server",
    [string]$Izlaz     = "$PSScriptRoot\..\rezultati\umdh",
    [int]$Trajanje     = 20,
    [switch]$AutoGasenje
)

$ErrorActionPreference = 'Stop'

$dbg    = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\Debuggers\x64'
$umdh   = Join-Path $dbg 'umdh.exe'
$gflags = Join-Path $dbg 'gflags.exe'
if (-not (Test-Path $umdh) -or -not (Test-Path $gflags)) {
    throw "Nema umdh.exe ili gflags.exe u $dbg. Instaliraj Debugging Tools for Windows (Windows SDK)."
}
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
    [Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
    throw 'gflags +ust trazi administratora: pokreni PowerShell kao administrator.'
}

$Bin       = (Resolve-Path $Bin).Path
$ServerDir = (Resolve-Path $ServerDir).Path
New-Item -ItemType Directory -Force $Izlaz | Out-Null
$Izlaz     = (Resolve-Path $Izlaz).Path
$tacke     = Join-Path $ServerDir 'tacke.txt'
Start-Transcript -Path (Join-Path $Izlaz 'umdh_log.txt') -Force | Out-Null

# Simboli: nas PDB iz Release foldera + Microsoft symbol server (kes u LOCALAPPDATA).
$env:_NT_SYMBOL_PATH = "$Bin;srv*$env:LOCALAPPDATA\symbols*https://msdl.microsoft.com/download/symbols"

# Snima heap servera u fajl.
function Snimi([int]$procesId, [string]$ime) {
    & $umdh "-p:$procesId" "-f:$(Join-Path $Izlaz $ime)" | Out-Null
    Write-Host "snimak: $ime"
}

# Jedan ciklus opterecenja: 10 operatera + 50 RTU-ova, pa ceka da svi klijenti odu.
function Ciklus([int]$broj) {
    $operateri = 1..10 | ForEach-Object {
        Start-Process (Join-Path $Bin 'Operater.exe') -ArgumentList '127.0.0.1', ($Trajanje + 3) -PassThru -NoNewWindow `
            -RedirectStandardOutput (Join-Path $Izlaz ("ciklus{0}_operater{1:D2}.txt" -f $broj, $_))
    }
    Start-Sleep -Milliseconds 500
    $rtu = Start-Process (Join-Path $Bin 'RtuSimulator.exe') -ArgumentList '50', '10000', $Trajanje, '20', "`"$tacke`"" `
        -PassThru -NoNewWindow -RedirectStandardOutput (Join-Path $Izlaz "ciklus${broj}_rtu.txt")
    $rtu | Wait-Process
    $operateri | Wait-Process
    Start-Sleep -Seconds 3
    Write-Host "ciklus $broj gotov"
}

& $gflags /i Server.exe +ust | Out-Host
try {
    # Ispis servera ide u fajl; tako server dobija svoju konzolu bez ulaza koji bi ga odmah ugasio.
    $server = Start-Process (Join-Path $Bin 'Server.exe') -WorkingDirectory $ServerDir -PassThru `
        -RedirectStandardOutput (Join-Path $Izlaz 'server.txt')
    $null = $server.Handle      # bez ovoga PowerShell 5.1 posle izlaza ne vraca ExitCode
    Start-Sleep -Seconds 3
    $slusa = Get-NetTCPConnection -LocalPort 27001, 27002 -State Listen -ErrorAction SilentlyContinue |
        Where-Object OwningProcess -eq $server.Id
    if ($server.HasExited -or @($slusa).Count -lt 2) {
        throw 'Server se nije pokrenuo ili ne slusa na portovima 27001 i 27002 (vidi server.txt).'
    }

    Snimi $server.Id 'snimak1_posle_starta.txt'
    Ciklus 1
    Snimi $server.Id 'snimak2_posle_ciklusa1.txt'
    Ciklus 2
    Snimi $server.Id 'snimak3_posle_ciklusa2.txt'

    & $umdh (Join-Path $Izlaz 'snimak1_posle_starta.txt') (Join-Path $Izlaz 'snimak2_posle_ciklusa1.txt') `
        "-f:$(Join-Path $Izlaz 'razlika_1_2.txt')"
    & $umdh (Join-Path $Izlaz 'snimak2_posle_ciklusa1.txt') (Join-Path $Izlaz 'snimak3_posle_ciklusa2.txt') `
        "-f:$(Join-Path $Izlaz 'razlika_2_3.txt')"

    Write-Host ''
    if ($AutoGasenje) {
        $pomocnik = Join-Path $PSScriptRoot 'pritisni_taster.py'
        $kod = "import importlib.util as u, sys; s = u.spec_from_file_location('p', sys.argv[1]); " +
               "m = u.module_from_spec(s); s.loader.exec_module(m); print('q poslato:', m.press_q(int(sys.argv[2])))"
        & python -I -c $kod $pomocnik $server.Id
    } else {
        Write-Host 'Ugasi server: u njegovom prozoru pritisni q (ili ENTER).'
    }
    $server.WaitForExit()
    Write-Host "Server je zavrsio sa kodom $($server.ExitCode)."
}
finally {
    & $gflags /i Server.exe -ust | Out-Host
}

Write-Host ''
Write-Host "Rezultati: $Izlaz"
Write-Host 'Pogledaj zbir na kraju razlika_1_2.txt i razlika_2_3.txt ("Total increase").'
Stop-Transcript | Out-Null
