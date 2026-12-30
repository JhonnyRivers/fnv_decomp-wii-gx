# M5 smoke validation authored by Codex, 2026-12-30.
param([ValidateSet("expanded", "retail")][string]$Profile = "expanded")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$log = Join-Path $root "build/wii/m5-adpcm-$Profile.log"
$userDir = Join-Path $root "build/wii/dolphin-m5-test"
$config = Join-Path $userDir "Config"
New-Item -ItemType Directory -Force -Path $config | Out-Null
@("[Hacks]", "EFBAccessEnable = True", "EFBToTextureEnable = False",
  "DeferEFBCopies = False") | Set-Content -Encoding ASCII (Join-Path $config "GFX.ini")
& (Join-Path $PSScriptRoot "run_dolphin.ps1") -Dol (Join-Path $root "build/fnv_wii.dol") `
    -Profile $Profile -TimeoutSec 8 -UserDir $userDir -LogOut $log
if (-not (Test-Path $log)) { throw "Dolphin log missing: $log" }
foreach ($marker in @("[M5] INPUT_OK", "[M5] DSP_ADPCM_OK", "[M5] AUDIO_PCM_COMPLETE", "[M0] FRAMES_10_OK")) {
    if (-not (Select-String -Quiet -SimpleMatch -Path $log -Pattern $marker)) {
        throw "Missing $marker in $log"
    }
}
if (Select-String -Quiet -Path $log -Pattern 'M5.*FAILED') { throw "M5 failure in $log" }
Write-Output "M5 smoke passed ($Profile): $log"
