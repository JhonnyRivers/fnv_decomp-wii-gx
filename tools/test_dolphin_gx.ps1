# GX readback validation authored by Codex, 2026-12-30.
param([ValidateSet("expanded", "retail")][string]$Profile = "expanded")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$userDir = Join-Path $root "build/wii/dolphin-gx-test"
$config = Join-Path $userDir "Config"
New-Item -ItemType Directory -Force -Path $config | Out-Null
@("[Hacks]", "EFBAccessEnable = True", "EFBToTextureEnable = False",
  "DeferEFBCopies = False") | Set-Content -Encoding ASCII (Join-Path $config "GFX.ini")
$log = Join-Path $root "build/wii/gx-$Profile.log"
& (Join-Path $PSScriptRoot "run_dolphin.ps1") -Dol (Join-Path $root "build/fnv_wii.dol") `
    -Profile $Profile -TimeoutSec 8 -UserDir $userDir -LogOut $log
if (-not (Test-Path $log) -or -not (Select-String -Quiet -SimpleMatch -Path $log -Pattern '[M4] GX_EFB_PIXELS_OK')) {
    throw "GX pixel validation failed. See $log"
}
