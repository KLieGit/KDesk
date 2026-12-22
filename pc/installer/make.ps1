# Builds build\KDesk-PC-Setup-<version>.exe from build\KDesk (the version is in kdesk.iss)
$ErrorActionPreference = 'Stop'
& 'D:\Tools\InnoSetup\ISCC.exe' /Qp "$PSScriptRoot\kdesk.iss"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
