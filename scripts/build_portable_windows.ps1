[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [string]$Workspace = ""
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$RequiredSourceFiles = @(
    "CMakeLists.txt",
    "CMakePresets.json",
    "BUILD-PORTABLE-WINDOWS.bat",
    "scripts/prepare_low_spec_deps.py",
    "scripts/build_low_spec_proto.py",
    "scripts/package_low_spec.py",
    "scripts/audit_pc_includes.py",
    "resources/proto/bedrock.ocproto",
    "external/glad/CMakeLists.txt",
    "src/pc/render/PcRenderBackend.cpp"
)
$MinimumFreeBytes = 5GB
$ExitCode = 0
$TranscriptStarted = $false
$RunRoot = $null
$LogPath = $null
$Succeeded = $false

function Invoke-MsysCommand {
    param(
        [Parameter(Mandatory = $true)][string]$Bash,
        [Parameter(Mandatory = $true)][string]$Command
    )
    $previousMsystem = $env:MSYSTEM
    $previousChere = $env:CHERE_INVOKING
    try {
        $env:MSYSTEM = "MINGW32"
        $env:CHERE_INVOKING = "yes"
        & $Bash -lc $Command
        $nativeExit = $LASTEXITCODE
        if ($nativeExit -ne 0) {
            throw "MSYS2 command failed with exit code ${nativeExit}: $Command"
        }
    }
    finally {
        $env:MSYSTEM = $previousMsystem
        $env:CHERE_INVOKING = $previousChere
    }
}

try {
    if (-not [Environment]::Is64BitOperatingSystem) {
        throw "This portable toolchain requires 64-bit Windows."
    }

    if ([string]::IsNullOrWhiteSpace($Workspace)) {
        if (-not [string]::IsNullOrWhiteSpace($env:OPTICRAFT_BUILD_TEMP)) {
            $Workspace = $env:OPTICRAFT_BUILD_TEMP
        } else {
            $Workspace = Join-Path $env:TEMP "OptiCraftPortableBuild"
        }
    }

    foreach ($relativePath in $RequiredSourceFiles) {
        $sourcePath = Join-Path $ProjectRoot ($relativePath.Replace("/", [System.IO.Path]::DirectorySeparatorChar))
        if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) {
            throw "The extracted source ZIP is incomplete. Missing: $relativePath"
        }
    }
    $readmePath = Join-Path $ProjectRoot "README_LOW_SPEC.md"
    if (-not (Select-String -LiteralPath $readmePath -Pattern "^# Compilar y ejecutar OptiCraft Lite" -Quiet)) {
        throw "The source archive does not contain the expected OptiCraft Lite build guide."
    }

    $Workspace = [System.IO.Path]::GetFullPath($Workspace)
    $ProjectPrefix = $ProjectRoot.TrimEnd([System.IO.Path]::DirectorySeparatorChar) + [System.IO.Path]::DirectorySeparatorChar
    if ($Workspace.Equals($ProjectRoot, [System.StringComparison]::OrdinalIgnoreCase) -or
        $Workspace.StartsWith($ProjectPrefix, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "Choose a temporary workspace outside the repository. Example: BUILD-PORTABLE-WINDOWS.bat E:\OCBuild"
    }

    New-Item -ItemType Directory -Force -Path $Workspace | Out-Null
    $workspaceDrive = [System.IO.DriveInfo]::new([System.IO.Path]::GetPathRoot($Workspace))
    if ($workspaceDrive.AvailableFreeSpace -lt $MinimumFreeBytes) {
        $freeGB = [math]::Round($workspaceDrive.AvailableFreeSpace / 1GB, 2)
        throw "The workspace drive has only $freeGB GB free. At least 5 GB free is required temporarily. Choose another drive."
    }

    $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
    $RunRoot = Join-Path $Workspace ("run-" + $stamp + "-" + $PID)
    New-Item -ItemType Directory -Path $RunRoot | Out-Null
    $LogPath = Join-Path $Workspace ("portable-build-" + $stamp + ".log")
    Start-Transcript -Path $LogPath -Force | Out-Null
    $TranscriptStarted = $true

    Write-Host "OptiCraft Lite portable Windows x86 build"
    Write-Host "Source:      $ProjectRoot"
    Write-Host "Temp space:  $RunRoot"
    Write-Host "Only the final ZIP will be kept in the repository."
    Write-Host ""

    Write-Host "[1/5] Reading the official MSYS2 archive metadata..."
    $releaseUri = "https://api.github.com/repos/msys2/msys2-installer/releases/tags/nightly-x86_64"
    $headers = @{
        "User-Agent" = "OptiCraft-Lite-Portable-Builder"
        "Accept" = "application/vnd.github+json"
    }
    $release = Invoke-RestMethod -Uri $releaseUri -Headers $headers -Method Get
    $asset = $release.assets | Where-Object { $_.name -eq "msys2-base-x86_64-latest.sfx.exe" } | Select-Object -First 1
    if ($null -eq $asset) {
        throw "The official MSYS2 release did not provide the expected x86_64 self-extracting archive."
    }
    $archivePath = Join-Path $RunRoot "msys2-base.sfx.exe"
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $archivePath -Headers $headers -UseBasicParsing
    $expectedHash = $null
    $assetDigest = $null
    if ($null -ne $asset.PSObject.Properties["digest"]) {
        $assetDigest = $asset.digest
    }
    if ($assetDigest -match "^sha256:([0-9a-fA-F]{64})$") {
        $expectedHash = $Matches[1].ToLowerInvariant()
    } else {
        $checksumPath = Join-Path $RunRoot "msys2-base.sfx.exe.sha256"
        Invoke-WebRequest -Uri ($asset.browser_download_url + ".sha256") -OutFile $checksumPath -Headers $headers -UseBasicParsing
        $checksumText = Get-Content -LiteralPath $checksumPath -Raw
        if ($checksumText -notmatch "([0-9a-fA-F]{64})") {
            throw "The official MSYS2 archive has no usable SHA-256 digest; refusing an unverified download."
        }
        $expectedHash = $Matches[1].ToLowerInvariant()
    }
    $actualHash = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actualHash -ne $expectedHash) {
        throw "MSYS2 archive SHA-256 mismatch. The archive will not be executed."
    }
    Write-Host "MSYS2 archive SHA-256 verified."

    Write-Host "[2/5] Extracting MSYS2 inside the temporary workspace..."
    $extractParent = Join-Path $RunRoot "extract"
    New-Item -ItemType Directory -Path $extractParent | Out-Null
    & $archivePath -y ("-o" + $extractParent)
    if ($LASTEXITCODE -ne 0) {
        throw "MSYS2 self-extraction failed with exit code $LASTEXITCODE."
    }
    $msysRoot = Join-Path $extractParent "msys64"
    $bashExe = Join-Path $msysRoot "usr\bin\bash.exe"
    if (-not (Test-Path -LiteralPath $bashExe -PathType Leaf)) {
        throw "MSYS2 extraction completed without usr\bin\bash.exe."
    }

    Write-Host "[3/5] Initializing and updating the temporary MSYS2 toolchain..."
    Invoke-MsysCommand -Bash $bashExe -Command " "
    Invoke-MsysCommand -Bash $bashExe -Command "pacman --noconfirm -Syuu"
    Invoke-MsysCommand -Bash $bashExe -Command "pacman --noconfirm -Syuu"

    $stageRoot = Join-Path $RunRoot "source"
    Write-Host "Copying the extracted ZIP source into the temporary build area..."
    $excludedDirectories = @(".git", "build", "bin", "dist", "cache", "external") | ForEach-Object {
        Join-Path $ProjectRoot $_
    }
    $robocopyArguments = @(
        $ProjectRoot, $stageRoot, "/E", "/COPY:DAT", "/R:1", "/W:1",
        "/NFL", "/NDL", "/NJH", "/NJS", "/NP", "/XD"
    ) + $excludedDirectories
    & robocopy.exe @robocopyArguments
    if ($LASTEXITCODE -ge 8) {
        throw "Could not stage the extracted source tree (robocopy exit code $LASTEXITCODE)."
    }
    $stagedExternal = Join-Path $stageRoot "external"
    New-Item -ItemType Directory -Force -Path $stagedExternal | Out-Null
    Copy-Item -LiteralPath (Join-Path $ProjectRoot "external\glad") -Destination $stagedExternal -Recurse -Force

    $runnerPath = Join-Path $RunRoot "build-portable.sh"
    $env:OC_STAGE_ROOT_WIN = $stageRoot
    $env:OC_RUN_ROOT_WIN = $RunRoot

    $bash = @'
#!/usr/bin/bash
set -Eeuo pipefail

STAGE="$(cygpath -u "$OC_STAGE_ROOT_WIN")"
RUN="$(cygpath -u "$OC_RUN_ROOT_WIN")"

mkdir -p "$RUN/msys-tmp" "$STAGE"
export TMPDIR="$RUN/msys-tmp"
WIN_TMP="$(cygpath -w "$RUN/msys-tmp")"
export TEMP="$WIN_TMP"
export TMP="$WIN_TMP"

echo "[4/5] Installing the compiler and build tools in the temporary MSYS2 root..."
pacman -S --needed --noconfirm git python mingw-w64-i686-gcc mingw-w64-i686-cmake mingw-w64-i686-ninja

export PATH="/mingw32/bin:/usr/bin:/bin:$PATH"
python --version
cmake --version
ninja --version
TARGET="$(g++ -dumpmachine)"
echo "Compiler target: $TARGET"
case "$TARGET" in
  i686-*-mingw*|i586-*-mingw*|i386-*-mingw*) ;;
  *) echo "ERROR: the installed compiler is not Windows x86 MinGW." >&2; exit 20 ;;
esac

echo "[4/5] Preparing the extracted source ZIP..."
cd "$STAGE"

echo "Restoring the exact pinned third-party dependency revisions..."
python scripts/prepare_low_spec_deps.py
python scripts/build_low_spec_proto.py
python scripts/audit_pc_includes.py --platform windows --profile pentium3 --arch x86

echo "Configuring 32-bit Windows Pentium III Release..."
cmake --preset gcc32-pentium3-release -DCMAKE_MAKE_PROGRAM=ninja
echo "Building with one job to limit RAM usage..."
cmake --build --preset gcc32-pentium3-release --parallel 1

echo "Running the complete configured CTest suite..."
ctest --test-dir build/gcc32-pentium3-release --output-on-failure --parallel 1

OUT="bin/gcc32-pentium3-release"
test -s "$OUT/OptiCraft.exe"
cp resources/proto/proto.pak "$OUT/proto.pak"

echo "Checking that the game starts..."
"$OUT/OptiCraft.exe" --help

echo "Verifying PE32 files and creating the no-assets package..."
python scripts/package_low_spec.py --bin "$OUT" --executables-only --output dist/OptiCraft-LowSpec-pentium3-windows-x86-no-assets.zip
test -s dist/OptiCraft-LowSpec-pentium3-windows-x86-no-assets.zip
echo "PORTABLE_BUILD_OK"
'@

    [System.IO.File]::WriteAllText($runnerPath, $bash.Replace("`r`n", "`n"), [System.Text.Encoding]::ASCII)
    $cygpath = Join-Path $msysRoot "usr\bin\cygpath.exe"
    $runnerPosix = & $cygpath -u $runnerPath
    if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($runnerPosix)) {
        throw "Could not convert the temporary build script path for MSYS2."
    }

    Write-Host "[4/5] Compiling from an isolated copy of the committed branch..."
    $command = 'bash "' + $runnerPosix + '"'
    Invoke-MsysCommand -Bash $bashExe -Command $command

    $packagePath = Join-Path $stageRoot "dist\OptiCraft-LowSpec-pentium3-windows-x86-no-assets.zip"
    if (-not (Test-Path -LiteralPath $packagePath -PathType Leaf)) {
        throw "The build completed without producing the expected ZIP."
    }

    Write-Host "[5/5] Copying the verified package into dist..."
    $destinationDir = Join-Path $ProjectRoot "dist"
    New-Item -ItemType Directory -Force -Path $destinationDir | Out-Null
    $destination = Join-Path $destinationDir "OptiCraft-LowSpec-pentium3-windows-x86-no-assets.zip"
    Copy-Item -LiteralPath $packagePath -Destination $destination -Force
    $Succeeded = $true
    Write-Host ""
    Write-Host "BUILD SUCCEEDED."
    Write-Host "Package: $destination"
    Write-Host "The temporary MSYS2 toolchain, dependencies and intermediate build files will now be deleted."
    Write-Host "This package intentionally does not contain proprietary game assets."
}
catch {
    $ExitCode = 1
    Write-Host ""
    Write-Host ("BUILD FAILED: " + $_.Exception.Message) -ForegroundColor Red
}
finally {
    if ($TranscriptStarted) {
        try { Stop-Transcript | Out-Null } catch {}
    }
    if ($null -ne $RunRoot -and (Test-Path -LiteralPath $RunRoot)) {
        try {
            Remove-Item -LiteralPath $RunRoot -Recurse -Force
        }
        catch {
            Write-Host "WARNING: temporary files could not all be removed: $RunRoot" -ForegroundColor Yellow
            $ExitCode = 1
        }
    }
    if ($Succeeded -and $null -ne $LogPath -and (Test-Path -LiteralPath $LogPath)) {
        Remove-Item -LiteralPath $LogPath -Force -ErrorAction SilentlyContinue
    }
    elseif ($null -ne $LogPath -and (Test-Path -LiteralPath $LogPath)) {
        Write-Host "Build log: $LogPath"
    }
}

exit $ExitCode
