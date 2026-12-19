# Pravi IKP_Projekat30_Dokumentacija.pdf iz dokumentacija.html pomocu Microsoft Edge-a (headless).
# Pokretanje iz bilo kog foldera:  .\dokumentacija\napravi_pdf.ps1

$ErrorActionPreference = 'Stop'

$edge = Join-Path ${env:ProgramFiles(x86)} 'Microsoft\Edge\Application\msedge.exe'
if (-not (Test-Path $edge)) {
    $edge = Join-Path $env:ProgramFiles 'Microsoft\Edge\Application\msedge.exe'
}
if (-not (Test-Path $edge)) {
    throw 'Microsoft Edge nije pronadjen.'
}

$html = Join-Path $PSScriptRoot 'dokumentacija.html'
$pdf  = Join-Path $PSScriptRoot 'IKP_Projekat30_Dokumentacija.pdf'
$url  = ([Uri]$html).AbsoluteUri
# Poseban privremeni profil, da Edge ne dira korisnikov profil.
$profil = Join-Path ([IO.Path]::GetTempPath()) 'ikp_edge_pdf'

$argumenti = @('--headless=new', '--disable-gpu', '--no-pdf-header-footer', '--allow-file-access-from-files',
               "--user-data-dir=$profil", "--print-to-pdf=$pdf", $url)
$p = Start-Process -FilePath $edge -ArgumentList $argumenti -PassThru -Wait -WindowStyle Hidden
if ($p.ExitCode -ne 0 -or -not (Test-Path $pdf)) {
    throw "Edge nije napravio PDF (izlazni kod $($p.ExitCode))."
}
Write-Host "PDF: $pdf"
