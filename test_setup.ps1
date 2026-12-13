# Run on a clean Windows test account. Never replace an existing installation.
$ErrorActionPreference = 'Stop'
$uninstall = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\millirim.Kascade_is1'
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs')) 'Kascade.lnk'
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'Kascade.lnk'
$folder = Join-Path ([IO.Path]::GetTempPath()) "Kascade тест $([guid]::NewGuid())"
$setup = Join-Path $PSScriptRoot 'dist/Kascade-Setup-x64.exe'
$program = Join-Path $folder 'Kascade.exe'
$uninstaller = Join-Path $folder 'unins000.exe'
function Get-KascadeRunValue {
    (Get-ItemProperty -LiteralPath $run -Name Kascade -ErrorAction SilentlyContinue).Kascade
}
function Invoke-KascadeSetup([string]$Exe, [string]$Options) {
    $log = [IO.Path]::GetTempFileName()
    $p = Start-Process -FilePath $Exe -WindowStyle Hidden -PassThru -Wait -ArgumentList (
        '/SP- /VERYSILENT /NORESTART /SUPPRESSMSGBOXES /LOG="' + $log + '" ' + $Options)
    if ($p.ExitCode) {
        Get-Content -LiteralPath $log -Tail 15
        throw "Installer exit code $($p.ExitCode) for $Exe $Options"
    }
    Remove-Item -LiteralPath $log
}
if ((Test-Path -LiteralPath $uninstall) -or (Test-Path -LiteralPath $shortcut) -or
    (Test-Path -LiteralPath $desktop) -or (Get-KascadeRunValue) -or
    (Get-Process -Name Kascade -ErrorAction SilentlyContinue)) {
    throw 'Test requires a clean Kascade installation state'
}
try {
    Invoke-KascadeSetup $setup ('/LANG=ru /DIR="' + $folder + '"')
    if (!(Test-Path -LiteralPath $program) -or !(Test-Path -LiteralPath $shortcut) -or
        (Get-KascadeRunValue) -or (Test-Path -LiteralPath $desktop)) { throw 'Fresh install failed' }
    $lnk = (New-Object -ComObject WScript.Shell).CreateShortcut($shortcut)
    if ($lnk.TargetPath -ne $program -or $lnk.Arguments -ne '--settings') { throw 'Broken shortcut' }
    Write-Output "Installed in $folder with startup off"
    Invoke-KascadeSetup $setup '/LANG=en /TASKS="desktopicon"'
    if (!(Test-Path -LiteralPath $desktop)) { throw 'Desktop shortcut missing' }
    Invoke-KascadeSetup $setup ''
    if (Get-KascadeRunValue) { throw 'Unexpected startup entry' }
    Write-Output 'Upgrade and desktop shortcut verified'
} finally {
    if (Test-Path -LiteralPath $uninstaller) { Invoke-KascadeSetup $uninstaller '' }
}
if ((Test-Path -LiteralPath $program) -or (Test-Path -LiteralPath $shortcut) -or
    (Test-Path -LiteralPath $uninstall) -or (Test-Path -LiteralPath $desktop) -or
    (Get-KascadeRunValue)) { throw 'Incomplete uninstall' }
Write-Output 'Uninstall verified'
