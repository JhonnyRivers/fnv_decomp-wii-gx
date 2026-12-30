# Synthetic world rendering validation authored by Codex.
# Build first with make -B -f Makefile.wii DEV_SD=1.
param([ValidateSet('expanded', 'retail')][string]$Profile = 'expanded')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    $work = Join-Path $root "build/wii/world-test-$Profile"
    $config = Join-Path $work 'Config'
    New-Item -ItemType Directory -Force -Path $config | Out-Null
    # Dolphin must perform EFB copies into RAM for the pixel readback.
    @('[Hacks]', 'EFBAccessEnable = True', 'EFBToTextureEnable = False',
      'DeferEFBCopies = False') | Set-Content -Encoding ASCII (Join-Path $config 'GFX.ini')
    $image = Join-Path $root 'build/wii/world-cell-fixture-v3.raw'
    if (-not (Test-Path -LiteralPath $image)) {
        & python tools/make_dev_sd_fixture.py $image
        if ($LASTEXITCODE -ne 0) { throw 'Could not create synthetic SD image.' }
    }
    $log = Join-Path $root "build/wii/world-test-$Profile.log"
    # Never accept a log left by an earlier run if Dolphin fails to start.
    if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log }
    & tools/run_dolphin.ps1 -Profile $Profile -TimeoutSec 18 -DevSd -SdImage $image `
        -UserDir $work -LogOut $log | Out-Null
    if (-not (Test-Path -LiteralPath $log)) { throw 'Dolphin did not produce a log.' }
    if (Select-String -Quiet -Path $log -Pattern 'GX_EFB_PIXELS_FAILED|GX_DRAW_FAILED') {
        throw "GX failure reported. See $log"
    }
    foreach ($marker in @('[M2] BSA_FIXTURE_OK', '[M6] STATIC_REFERENCE_FIXTURE_OK',
                          '[M6] CAMERA_OK', '[M4] GX_EFB_PIXELS_OK', '[M0] FRAMES_10_OK')) {
        if (-not (Select-String -Quiet -SimpleMatch -Path $log -Pattern $marker)) {
            throw "Missing $marker. See $log"
        }
    }
    Write-Output "World GX validation passed ($Profile). Log: $log"
} finally {
    Pop-Location
}
