[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [string]$Workspace = ""
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$ExpectedBranch = "fix/critical-build-docs-backend"
$MinimumFreeBytes = 5GB
$ExitCode = 0
$TranscriptStarted = $false
$RunRoot = $null
$LogPath = $null
$Succeeded = $false

function Invoke-MsysCommand {
    param(
        [Parameter(Mandatory = $true)][string]$Shell,
        [Parameter(Mandatory = $true)][string]$Command
    )
    & $Shell -defterm -no-start -mingw32 -c $Command
    $nativeExit = $LASTEXITCODE
    if ($nativeExit -ne 0) {
        throw "MSYS2 command failed with exit code $nativeExit: $Command"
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

    Write-Host "[1/6] Reading the official MSYS2 archive metadata..."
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
    if ($asset.digest -notmatch "^sha256:([0-9a-fA-F]{64})$") {
        throw "GitHub did not provide a SHA-256 digest for the MSYS2 archive; refusing an unverified download."
    }
    $expectedHash = $Matches[1].ToLowerInvariant()
    $archivePath = Join-Path $RunRoot "msys2-base.sfx.exe"
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $archivePath -Headers $headers -UseBasicParsing
    $actualHash = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actualHash -ne $expectedHash) {
        throw "MSYS2 archive SHA-256 mismatch. The archive will not be executed."
    }
    Write-Host "MSYS2 archive SHA-256 verified."

    Write-Host "[2/6] Extracting MSYS2 inside the temporary workspace..."
    $extractParent = Join-Path $RunRoot "extract"
    New-Item -ItemType Directory -Path $extractParent | Out-Null
    & $archivePath -y ("-o" + $extractParent)
    if ($LASTEXITCODE -ne 0) {
        throw "MSYS2 self-extraction failed with exit code $LASTEXITCODE."
    }
    $msysRoot = Join-Path $extractParent "msys64"
    $msysShell = Join-Path $msysRoot "msys2_shell.cmd"
    if (-not (Test-Path -LiteralPath $msysShell -PathType Leaf)) {
        throw "MSYS2 extraction completed without the expected msys2_shell.cmd."
    }

    Write-Host "[3/6] Updating the temporary toolchain..."
    Invoke-MsysCommand -Shell $msysShell -Command "pacman -Syu --noconfirm"

    $stageRoot = Join-Path $RunRoot "source"
    $runnerPath = Join-Path $RunRoot "build-portable.sh"
    $env:OC_PROJECT_ROOT_WIN = $ProjectRoot
    $env:OC_STAGE_ROOT_WIN = $stageRoot
    $env:OC_RUN_ROOT_WIN = $RunRoot
    $env:OC_EXPECTED_BRANCH = $ExpectedBranch

    $bash = @'
#!/usr/bin/bash
set -Eeuo pipefail

PROJECT="$(cygpath -u "$OC_PROJECT_ROOT_WIN")"
STAGE="$(cygpath -u "$OC_STAGE_ROOT_WIN")"
RUN="$(cygpath -u "$OC_RUN_ROOT_WIN")"

mkdir -p "$RUN/msys-tmp" "$STAGE"
export TMPDIR="$RUN/msys-tmp"
WIN_TMP="$(cygpath -w "$RUN/msys-tmp")"
export TEMP="$WIN_TMP"
export TMP="$WIN_TMP"

echo "[4/6] Installing the compiler and build tools in the temporary MSYS2 root..."
pacman -Syu --noconfirm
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

echo "[5/6] Checking the checkout and staging only committed source files..."
BRANCH="$(git -C "$PROJECT" branch --show-current)"
if [ "$BRANCH" != "$OC_EXPECTED_BRANCH" ]; then
  echo "ERROR: expected branch '$OC_EXPECTED_BRANCH', got '$BRANCH'." >&2
  exit 21
fi
if [ -n "$(git -C "$PROJECT" status --porcelain --untracked-files=no)" ]; then
  echo "ERROR: tracked files have local modifications. Commit or revert them before building." >&2
  exit 22
fi
git -C "$PROJECT" cat-file -e HEAD:BUILD-PORTABLE-WINDOWS.bat
git -C "$PROJECT" archive --format=tar HEAD | tar -xf - -C "$STAGE"
cd "$STAGE"

echo "Restoring the exact pinned third-party dependency revisions..."
python scripts/prepare_low_spec_deps.py
python scripts/build_low_spec_proto.py

echo "Configuring 32-bit Windows Legacy Release..."
cmake --preset gcc32-legacy-release -DCMAKE_MAKE_PROGRAM=ninja
echo "Building with one job to limit RAM usage..."
cmake --build --preset gcc32-legacy-release --parallel 1

echo "Running the complete configured CTest suite..."
ctest --test-dir build/gcc32-legacy-release --output-on-failure --parallel 1

OUT="bin/gcc32-legacy-release"
test -s "$OUT/OptiCraft.exe"
test -s "$OUT/OptiCraftLauncher.exe"
cp resources/proto/proto.pak "$OUT/proto.pak"

echo "Checking that the game and launcher start their self-tests..."
"$OUT/OptiCraft.exe" --help
"$OUT/OptiCraftLauncher.exe" --self-test

echo "Verifying PE32 files and creating the no-assets package..."
python scripts/package_low_spec.py --executables-only --output dist/OptiCraft-LowSpec-windows-x86-no-assets.zip
test -s dist/OptiCraft-LowSpec-windows-x86-no-assets.zip
echo "PORTABLE_BUILD_OK"
'@

    [System.IO.File]::WriteAllText($runnerPath, $bash.Replace("`r`n", "`n"), [System.Text.Encoding]::ASCII)
    $cygpath = Join-Path $msysRoot "usr\bin\cygpath.exe"
    $runnerPosix = & $cygpath -u $runnerPath
    if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($runnerPosix)) {
        throw "Could not convert the temporary build script path for MSYS2."
    }

    Write-Host "[4/6] Compiling from an isolated copy of the committed branch..."
    $command = 'bash "' + $runnerPosix + '"'
    Invoke-MsysCommand -Shell $msysShell -Command $command

    $packagePath = Join-Path $stageRoot "dist\OptiCraft-LowSpec-windows-x86-no-assets.zip"
    if (-not (Test-Path -LiteralPath $packagePath -PathType Leaf)) {
        throw "The build completed without producing the expected ZIP."
    }

    Write-Host "[6/6] Copying the verified package into dist..."
    $destinationDir = Join-Path $ProjectRoot "dist"
    New-Item -ItemType Directory -Force -Path $destinationDir | Out-Null
    $destination = Join-Path $destinationDir "OptiCraft-LowSpec-windows-x86-no-assets.zip"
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
