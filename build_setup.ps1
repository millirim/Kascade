param([string]$Compiler = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe")
$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
    if (!(Test-Path -LiteralPath $Compiler)) { $Compiler = (Get-Command ISCC.exe).Source }
    $stage = Join-Path $PSScriptRoot 'build/setup-files'
    if (Test-Path -LiteralPath $stage) {
        $resolved = (Resolve-Path -LiteralPath $stage).Path
        if ($resolved -ne [IO.Path]::GetFullPath($stage) -or
            (Get-Item -LiteralPath $stage).LinkType -or (Get-Item -LiteralPath build).LinkType) {
            throw "Unexpected staging directory"
        }
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
    Expand-Archive -LiteralPath dist/Kascade-Windows-x64.zip -DestinationPath $stage
    & $Compiler /Qp setup.iss
    if ($LASTEXITCODE) { throw "Inno Setup failed ($LASTEXITCODE)" }
    Get-ChildItem dist/Kascade-*.zip,dist/Kascade-Setup-x64.exe | ForEach-Object {
        "$((Get-FileHash $_.FullName).Hash.ToLowerInvariant())  $($_.Name)"
    } | Set-Content dist/SHA256SUMS.txt -Encoding ascii
} finally {
    Pop-Location
}
