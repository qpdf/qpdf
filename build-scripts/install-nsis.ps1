# Install NSIS with its large strings build, which must match the NSIS version exactly. The standard
# build can't read a PATH longer than its string limit, so installers it creates can't add qpdf to
# such a PATH. To update NSIS, run build-scripts/update-nsis. See #1134.
$version = '3.13'
$sha256 = '8096BC89CB01B9E726CC09FEFEF86E977CE934005200468B649E39A1CE6C969F'

$ErrorActionPreference = 'Stop'

choco install nsis --version="$version.0" --allow-downgrade -y --no-progress
if ($LASTEXITCODE -ne 0) {
    throw "installing NSIS $version failed"
}

$nsis = "${env:ProgramFiles(x86)}\NSIS"
$zip = Join-Path ([IO.Path]::GetTempPath()) "nsis-$version-strlen_8192.zip"
$url = "https://downloads.sourceforge.net/project/nsis/NSIS%203/$version/nsis-$version-strlen_8192.zip"
curl.exe -fsSL --retry 5 --retry-all-errors -o $zip $url
if ($LASTEXITCODE -ne 0) {
    throw "downloading $url failed"
}
if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $sha256) {
    throw "checksum mismatch for $url"
}
Expand-Archive -Path $zip -DestinationPath $nsis -Force

if (-not ((& "$nsis\makensis.exe" /HDRINFO | Out-String) -match 'NSIS_MAX_STRLEN=8192\b')) {
    throw 'makensis is not the large strings build'
}
