# Builds build\KDesk-PC-Setup-<version>.exe from build\KDesk (the version is in kdesk.iss)
$ErrorActionPreference = 'Stop'
$iscc = 'D:\Tools\InnoSetup\ISCC.exe', "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup not found' }
& $iscc /Qp "$PSScriptRoot\kdesk.iss"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
