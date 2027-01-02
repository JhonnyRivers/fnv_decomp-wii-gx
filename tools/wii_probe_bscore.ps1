# Wii portability adaptations authored by Codex, 2026-12-30.
param(
    [string]$Compiler = "C:\devkitPro\devkitPPC\bin\powerpc-eabi-g++.exe"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if (-not (Test-Path -LiteralPath $Compiler)) { throw "Compiler not found: $Compiler" }
$out = Join-Path $root "build/wii/bscore-probe"
New-Item -ItemType Directory -Force -Path $out | Out-Null
Push-Location $root
try {
    $results = foreach ($file in Get-ChildItem src/bscore -Filter *.cpp | Sort-Object Name) {
        $stem = [System.IO.Path]::GetFileNameWithoutExtension($file.Name)
        $log = Join-Path $out ($stem + ".log")
        $obj = Join-Path $out ($stem + ".o")
        $ErrorActionPreference = "Continue"
        & $Compiler -std=gnu++17 -fno-exceptions -frtti -DGEKKO -DHW_RVL -Iinclude -Iplatform/wii -Iplatform/wii/compat -include platform/wii/compat/msvc_compat.h -fmax-errors=3 -c $file.FullName -o $obj *> $log
        $ErrorActionPreference = "Stop"
        [pscustomobject]@{ File = $file.Name; Exit = $LASTEXITCODE }
    }
    $results | Export-Csv (Join-Path $out "results.csv") -NoTypeInformation
    $passed = @($results | Where-Object Exit -eq 0).Count
    Write-Host "bscore: $passed/$($results.Count) unidades compiladas"
    $results | Where-Object Exit -ne 0 | Format-Table -AutoSize
    if ($passed -ne $results.Count) { exit 1 }
} finally {
    Pop-Location
}
