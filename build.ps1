# Baut Nachtflut mit den Visual Studio Build Tools (C++). Aufruf: powershell -ExecutionPolicy Bypass -File build.ps1
param([switch]$Debug)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$vsw = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vsw)) { throw 'Visual Studio Build Tools 2022 mit C++ werden benoetigt.' }
$vs = & $vsw -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
New-Item -ItemType Directory -Force build, dist | Out-Null
$opt = if ($Debug) { '/Od /Zi /MTd' } else { '/O2 /MT /DNDEBUG' }
# Programmsymbol einbinden
$ver = [regex]::Match([IO.File]::ReadAllText("$PSScriptRoot\CHANGELOG.md"), '(?m)^## (\d+)\.(\d+)\.(\d+)'); $v4 = "$($ver.Groups[1]),$($ver.Groups[2]),$($ver.Groups[3]),0"; $vs3 = "$($ver.Groups[1]).$($ver.Groups[2]).$($ver.Groups[3])"
@"
1 ICON "assets/nachtflut.ico"
1 VERSIONINFO
FILEVERSION $v4
PRODUCTVERSION $v4
FILEOS 0x40004
FILETYPE 1
{
 BLOCK "StringFileInfo" { BLOCK "040704B0" {
  VALUE "CompanyName", "Tim Achteresch"
  VALUE "FileDescription", "NACHTFLUT"
  VALUE "FileVersion", "$vs3"
  VALUE "InternalName", "Nachtflut"
  VALUE "LegalCopyright", "Tim Achteresch"
  VALUE "OriginalFilename", "Nachtflut.exe"
  VALUE "ProductName", "NACHTFLUT"
  VALUE "ProductVersion", "$vs3"
 } }
 BLOCK "VarFileInfo" { VALUE "Translation", 0x407, 1200 }
}
"@ | Set-Content build\app.rc -Encoding ascii
# Nur geaenderte Dateien uebersetzen: juengstes Datum der Quelle samt eingebundener Header gegen die Objektdatei
$stamp = @{}
function Get-SourceStamp($file) {
    if ($stamp.ContainsKey($file)) { return $stamp[$file] }
    $t = (Get-Item $file).LastWriteTimeUtc; $stamp[$file] = $t; $dir = Split-Path $file
    foreach ($m in [regex]::Matches([IO.File]::ReadAllText($file), '#include "([^"]+)"')) { $h = [IO.Path]::GetFullPath((Join-Path $dir $m.Groups[1].Value)); if (Test-Path $h) { $u = Get-SourceStamp $h; if ($u -gt $t) { $t = $u } } }
    $stamp[$file] = $t; return $t
}
$cpp = Get-ChildItem src -Recurse -Filter *.cpp
$todo = $cpp | Where-Object { $o = "build\$($_.BaseName).obj"; -not (Test-Path $o) -or (Get-SourceStamp $_.FullName) -gt (Get-Item $o).LastWriteTimeUtc }
$src = ($todo | ForEach-Object { '"' + $_.FullName + '"' }) -join ' '
$obj = ($cpp | ForEach-Object { "build\$($_.BaseName).obj" }) -join ' '
# Epic Online Services: das SDK liegt nicht im Projekt (eigener Vertrag mit Epic). Ohne third_party\eos entsteht eine Fassung nur mit direkter Verbindung.
$eos = (Test-Path third_party\eos\SDK\Include\eos_sdk.h) -and (Test-Path third_party\eos\keys.h)
$eosC = if ($eos) { '/DNF_EOS /Ithird_party\eos /Ithird_party\eos\SDK\Include' } else { '' }
$eosL = if ($eos) { 'third_party\eos\SDK\Lib\EOSSDK-Win64-Shipping.lib delayimp.lib /DELAYLOAD:EOSSDK-Win64-Shipping.dll' } else { '' }
$compile = if ($src) { "cl /c /nologo /std:c++20 /utf-8 /EHsc /W3 /MP /fp:fast /D_CRT_SECURE_NO_WARNINGS /DUNICODE $opt /Ithird_party\gl /Ithird_party\openal $eosC /Fobuild\ /Fdbuild\ $src || exit /b 1" } else { '' }
@"
@echo off
call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
rc /nologo /fo build\app.res build\app.rc || exit /b 1
$compile
link /nologo /SUBSYSTEM:WINDOWS /OUT:dist\Nachtflut.exe $obj build\app.res third_party\openal\lib\OpenAL32.lib opengl32.lib user32.lib gdi32.lib shell32.lib ole32.lib windowscodecs.lib ws2_32.lib oleaut32.lib $eosL
"@ | Set-Content build\build.cmd -Encoding ascii
cmd /c build\build.cmd
if ($LASTEXITCODE) { throw "Kompilieren fehlgeschlagen ($LASTEXITCODE)" }
Copy-Item third_party\openal\bin\OpenAL32.dll dist -Force
if ($eos) { Copy-Item third_party\eos\SDK\Bin\EOSSDK-Win64-Shipping.dll dist -Force; Copy-Item third_party\eos\ThirdPartyNotices\ThirdPartySoftwareNotice.txt dist\Epic-Hinweise.txt -Force }
Copy-Item NUTZUNG.txt dist -Force
Copy-Item third_party\openal\COPYING dist\OpenAL-Soft-LGPL.txt -Force
robocopy assets dist\assets /MIR /XF *.gltf *.bin /NFL /NDL /NJH /NJS /NP | Out-Null; if ($LASTEXITCODE -ge 8) { throw 'Kopieren der Assets fehlgeschlagen' }; $global:LASTEXITCODE = 0
Write-Host 'Fertig: dist\Nachtflut.exe'
