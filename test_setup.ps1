# Run on a clean Windows test account. Never replace an existing installation.
$ErrorActionPreference = 'Stop'
$uninstall = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\millirim.Kascade_is1'
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs')) 'Kascade.lnk'
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'Kascade.lnk'
$loginLink = Join-Path ([Environment]::GetFolderPath('Startup')) 'Kascade.lnk'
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
if ((Test-Path -LiteralPath $loginLink) -or (Test-Path -LiteralPath $uninstall) -or (Test-Path -LiteralPath $shortcut) -or
    (Test-Path -LiteralPath $desktop) -or (Get-KascadeRunValue) -or
    (Get-Process -Name Kascade -ErrorAction SilentlyContinue)) {
    throw 'Test requires a clean Kascade installation state'
}
try {
    Invoke-KascadeSetup $setup ('/LANG=ru /DIR="' + $folder + '"')
    if (!(Test-Path -LiteralPath $program) -or !(Test-Path -LiteralPath $shortcut) -or
        (Get-KascadeRunValue) -or (Test-Path -LiteralPath $desktop)) { throw 'Fresh install failed' }
    # The runner can use a DOS short name for TEMP. Compare file identities.
    $shell = New-Object -ComObject Shell.Application
    $lnk = $shell.NameSpace((Split-Path $shortcut)).ParseName('Kascade.lnk').GetLink
    $target = $lnk.Path
    Write-Output "Start shortcut points to $target $($lnk.Arguments), expected $program --settings"
    if (!$target -or $lnk.Arguments -ne '--settings') { throw 'Missing shortcut target or arguments' }
    python -c "import os,sys; sys.exit(0 if os.path.samefile(sys.argv[1],sys.argv[2]) else 1)" $target $program
    if ($LASTEXITCODE) { throw 'Broken shortcut' }
    if (Test-Path -LiteralPath $loginLink) { throw 'Unexpected startup shortcut' }
    Write-Output "Installed in $folder with startup off"
    Invoke-KascadeSetup $setup '/LANG=en /TASKS="desktopicon,startup"'
    if (!(Test-Path -LiteralPath $desktop)) { throw 'Desktop shortcut missing' }
    Invoke-KascadeSetup $setup ''
    $login = $shell.NameSpace((Split-Path $loginLink)).ParseName('Kascade.lnk').GetLink
    if (!$login.Path -or $login.Arguments) { throw 'Invalid sign-in shortcut' }
    python -c "import os,sys; sys.exit(0 if os.path.samefile(sys.argv[1],sys.argv[2]) else 1)" $login.Path $program
    if ($LASTEXITCODE) { throw 'Wrong sign-in target' }
    if (Get-KascadeRunValue) { throw 'Unexpected startup entry' }
    Write-Output 'Upgrade and desktop shortcut verified'
} finally {
    if (Test-Path -LiteralPath $uninstaller) { Invoke-KascadeSetup $uninstaller '' }
}
if ((Test-Path -LiteralPath $loginLink) -or (Test-Path -LiteralPath $program) -or (Test-Path -LiteralPath $shortcut) -or
    (Test-Path -LiteralPath $uninstall) -or (Test-Path -LiteralPath $desktop) -or
    (Get-KascadeRunValue)) { throw 'Incomplete uninstall' }
Write-Output 'Uninstall verified'
