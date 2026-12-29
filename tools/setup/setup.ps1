# Baut das Spiel und daraus eine einzige Installationsdatei: build\setup\Nachtflut-Setup-<Version>.exe
# Aufruf: powershell -ExecutionPolicy Bypass -File tools\setup\setup.ps1 -Inno <Ordner von Inno Setup> [-Zertifikat <Fingerabdruck>]
param([Parameter(Mandatory)][string]$Inno, [string]$Zertifikat, [switch]$OhneBau)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."; Set-Location $root
if (-not $OhneBau) { & .\build.ps1 }
$version = [regex]::Match([IO.File]::ReadAllText("$root\CHANGELOG.md"), '(?m)^## (\d+\.\d+\.\d+)').Groups[1].Value
$sign = $null
if ($Zertifikat) {
    $sign = (Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" | Sort-Object FullName | Select-Object -Last 1).FullName
    if (-not $sign) { throw 'signtool.exe aus dem Windows SDK fehlt.' }
}
$p = 'build\paket'; if (Test-Path $p) { Remove-Item $p -Recurse -Force }; New-Item -ItemType Directory $p | Out-Null
foreach ($f in 'Nachtflut.exe', 'OpenAL32.dll', 'OpenAL-Soft-LGPL.txt', 'NUTZUNG.txt') { Copy-Item "dist\$f" $p }
foreach ($f in 'EOSSDK-Win64-Shipping.dll', 'Epic-Hinweise.txt') { if (Test-Path "dist\$f") { Copy-Item "dist\$f" $p } }
Copy-Item CHANGELOG.md $p; Copy-Item dist\assets $p -Recurse
$par = @("/DVersion=$version", '/Q')
if ($sign) {
    $time = 'http://timestamp.digicert.com'
    & $sign sign /q /sha1 $Zertifikat /fd SHA256 /tr $time /td SHA256 /d NACHTFLUT "$p\Nachtflut.exe"; if ($LASTEXITCODE) { throw 'Signieren fehlgeschlagen' }
    $par += '/DSign', ('/Seigen=$q' + $sign + '$q sign /q /sha1 ' + $Zertifikat + ' /fd SHA256 /tr ' + $time + ' /td SHA256 /d NACHTFLUT $f')
}
& "$Inno\ISCC.exe" @par "$PSScriptRoot\nachtflut.iss"; if ($LASTEXITCODE) { throw "Inno Setup meldet Fehler $LASTEXITCODE" }
Get-Item "build\setup\Nachtflut-Setup-$version.exe" | Select-Object Name, Length
