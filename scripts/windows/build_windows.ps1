<#
.SYNOPSIS
  Builds MapMap on Windows, gathers the Qt libraries next to it and makes the installer.

.DESCRIPTION
  Builds MapMap with Qt 6 and MinGW, the same way as the automated Windows build:

    1. qmake and mingw32-make, in release mode;
    2. windeployqt copies the Qt libraries next to MapMap\MapMap.exe;
    3. the shipped shaders are copied to MapMap\shaders, where they can be edited;
    4. Inno Setup, if installed, packs the folder into dist\MapMap-<version>-windows-x64-setup.exe.

  Qt is found in this order: -QtDir, the environment variable QTDIR, then C:\Qt\<QtVersion>\mingw_64.
  With -InstallQt, Qt and MinGW are downloaded into C:\Qt with aqtinstall (needs Python 3).

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\build_windows.ps1 -InstallQt

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\windows\build_windows.ps1 -QtDir C:\Qt\6.8.0\mingw_64 -Test
#>
[CmdletBinding()]
param(
  # The Qt folder of the MinGW kit, such as C:\Qt\6.8.0\mingw_64.
  [string]$QtDir = $env:QTDIR,
  # The version of Qt to look for or to install, the one of the automated builds by default.
  [string]$QtVersion = "6.8.0",
  # The MinGW folder, such as C:\Qt\Tools\mingw1310_64. Found next to Qt if not given.
  [string]$MinGWDir = "",
  # Where -InstallQt puts Qt.
  [string]$QtRoot = "C:\Qt",
  # Downloads Qt, Qt Multimedia and MinGW with aqtinstall before building.
  [switch]$InstallQt,
  # Builds and runs the unit tests too.
  [switch]$Test,
  # Skips the installer, even when Inno Setup is installed.
  [switch]$NoInstaller,
  # Deletes the objects of an earlier build first.
  [switch]$Clean
)

$ErrorActionPreference = "Stop"
$Repo = Resolve-Path (Join-Path $PSScriptRoot "..\..")
Set-Location $Repo

function Step($text) { Write-Host "`n== $text" -ForegroundColor Cyan }

function Invoke-Checked {
  param([string]$Program, [string[]]$Arguments)
  & $Program @Arguments
  if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}

if ($InstallQt) {
  Step "Installing Qt $QtVersion and MinGW into $QtRoot with aqtinstall"
  Invoke-Checked "python" @("-m", "pip", "install", "--upgrade", "aqtinstall")
  Invoke-Checked "python" @("-m", "aqt", "install-qt", "windows", "desktop", $QtVersion, "win64_mingw",
                            "-m", "qtmultimedia", "qthttpserver", "qtwebsockets", "-O", $QtRoot)
  Invoke-Checked "python" @("-m", "aqt", "install-tool", "windows", "desktop", "tools_mingw1310",
                            "qt.tools.win64_mingw1310", "-O", $QtRoot)
  if (-not $QtDir) { $QtDir = Join-Path $QtRoot "$QtVersion\mingw_64" }
}

if (-not $QtDir) { $QtDir = Join-Path $QtRoot "$QtVersion\mingw_64" }
if (-not (Test-Path (Join-Path $QtDir "bin\qmake.exe"))) {
  throw "Qt not found in '$QtDir'. Give -QtDir, set QTDIR, or run with -InstallQt."
}

if (-not $MinGWDir) {
  $tools = Join-Path (Split-Path (Split-Path $QtDir -Parent) -Parent) "Tools"
  $found = Get-ChildItem -Path $tools -Directory -Filter "mingw*_64" -ErrorAction SilentlyContinue |
           Sort-Object Name -Descending | Select-Object -First 1
  if ($found) { $MinGWDir = $found.FullName }
}
if (-not $MinGWDir -or -not (Test-Path (Join-Path $MinGWDir "bin\mingw32-make.exe"))) {
  throw "MinGW not found. Give -MinGWDir, such as C:\Qt\Tools\mingw1310_64."
}

$env:PATH = "$QtDir\bin;$MinGWDir\bin;$env:PATH"
$jobs = [Environment]::ProcessorCount
$version = (Select-String -Path "mapmap.pro" -Pattern '^MAPMAP_VERSION\s*=\s*(\S+)').Matches[0].Groups[1].Value
Write-Host "MapMap $version, Qt in $QtDir, MinGW in $MinGWDir"

if ($Clean -and (Test-Path "Makefile")) {
  Step "Cleaning"
  & mingw32-make distclean | Out-Null
}

Step "Building MapMap"
Invoke-Checked "qmake" @("mapmap.pro", "CONFIG+=release")
Invoke-Checked "mingw32-make" @("-j$jobs")

if ($Test) {
  Step "Building and running the tests"
  Push-Location tests
  try {
    $env:QT_QPA_PLATFORM = "offscreen"
    Invoke-Checked "qmake" @("tests.pro")
    Invoke-Checked "mingw32-make" @("-j$jobs")
    Invoke-Checked "mingw32-make" @("check")
  } finally {
    Remove-Item Env:\QT_QPA_PLATFORM -ErrorAction SilentlyContinue
    Pop-Location
  }
}

Step "Gathering the Qt libraries"
# MapMap draws with OpenGL: the Direct3D shader compilers are not needed.
Invoke-Checked "windeployqt" @("--release", "--no-system-dxc-compiler", "--no-system-d3d-compiler",
                               "MapMap\MapMap.exe")
if (Test-Path "MapMap\shaders") { Remove-Item -Recurse -Force "MapMap\shaders" }
Copy-Item -Recurse "resources\shaders" "MapMap\shaders"
Write-Host "MapMap is ready in $Repo\MapMap: run MapMap.exe."

if ($NoInstaller) { return }

$iscc = (Get-Command "iscc.exe" -ErrorAction SilentlyContinue).Source
if (-not $iscc) {
  $iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
            "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") |
          Where-Object { Test-Path $_ } | Select-Object -First 1
}
if (-not $iscc) {
  Write-Warning "Inno Setup 6 is not installed: no installer made. Get it from https://jrsoftware.org/isdl.php or run 'winget install JRSoftware.InnoSetup'."
  return
}

Step "Making the installer"
New-Item -ItemType Directory -Force -Path "dist" | Out-Null
Invoke-Checked $iscc @("/Q", "/DAppVersion=$version", "/DSourceDir=$Repo\MapMap", "/DOutputDir=$Repo\dist",
                       "scripts\windows\mapmap.iss")
Get-ChildItem "dist\*-setup.exe" | ForEach-Object { Write-Host "Installer: $($_.FullName)" }
