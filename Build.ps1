param([string] $Out = "",[switch] $TestBuild,
      [ValidatePattern('^[A-Za-z0-9._-]+/[A-Za-z0-9._-]+$')][string] $ReleaseRepo)
$ErrorActionPreference="Stop"
if ([string]::IsNullOrWhiteSpace($Out)) { $Out = if ($TestBuild) { "MikuDesk.test.exe" } else { "MikuDesk.exe" } }
Push-Location $PSScriptRoot
try {
    zig rc /c65001 -- resources.rc app.res
    if ($LASTEXITCODE) {throw 'Resource error'}
    $Modes = if ($TestBuild) { "-DMIKU_TEST" } else { "-DMIKU_RELEASE" }
    $ReleaseFlags = if ($ReleaseRepo) { "-DMIKUDESK_RELEASE_REPO=$ReleaseRepo" }
    zig c++ -target x86_64-windows-gnu -mcpu=x86_64 $Modes $ReleaseFlags -std=c++17 -Os -g0 -DNDEBUG -ffunction-sections -fdata-sections '-Wl,--gc-sections' '-Wl,--subsystem,windows' -municode Main.cpp app.res -o $Out -lgdiplus -luser32 -lgdi32 -lshell32 -lshlwapi -lcomdlg32 -lole32 -loleaut32 -luuid -lwindowscodecs -lwinhttp -lcrypt32 -ldwmapi -lshcore -lwtsapi32 -ladvapi32 -lpowrprof -lpsapi -ldcomp -ld3d11 -ldxgi -lmfuuid -lapi-ms-win-core-winrt-l1-1-0 -lapi-ms-win-core-winrt-string-l1-1-0
    if ($LASTEXITCODE) { throw 'C++ build error' }
    Get-Item -LiteralPath $Out | Select-Object Name,Length
} finally {Pop-Location}

