# Baut Nachtflut mit den Visual Studio Build Tools (C++). Aufruf: powershell -ExecutionPolicy Bypass -File build.ps1
param([switch]$Debug)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$vsw = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vsw)) { throw 'Visual Studio Build Tools 2022 mit C++ werden benoetigt.' }
$vs = & $vsw -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
New-Item -ItemType Directory -Force build, dist | Out-Null
$opt = if ($Debug) { '/Od /Zi /MTd' } else { '/O2 /GL /MT /DNDEBUG' }
# Programmsymbol einbinden
Set-Content build\app.rc "1 ICON `"assets/nachtflut.ico`"" -Encoding ascii
$src = (Get-ChildItem src -Recurse -Filter *.cpp | ForEach-Object { '"' + $_.FullName + '"' }) -join ' '
@"
@echo off
call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
rc /nologo /fo build\app.res build\app.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /W3 /MP /fp:fast /D_CRT_SECURE_NO_WARNINGS /DUNICODE $opt /Ithird_party\gl /Ithird_party\openal /Fobuild\ /Fdbuild\ $src /Fe:dist\Nachtflut.exe build\app.res /link /SUBSYSTEM:WINDOWS /LTCG third_party\openal\lib\OpenAL32.lib opengl32.lib user32.lib gdi32.lib shell32.lib ole32.lib
"@ | Set-Content build\build.cmd -Encoding ascii
cmd /c build\build.cmd
if ($LASTEXITCODE) { throw "Kompilieren fehlgeschlagen ($LASTEXITCODE)" }
Copy-Item third_party\openal\bin\OpenAL32.dll dist -Force
Copy-Item third_party\openal\COPYING dist\OpenAL-Soft-LGPL.txt -Force
Write-Host 'Fertig: dist\Nachtflut.exe'
