# Module compilation probe authored by Codex, 2026-12-30.
param(
    [string]$Module = "src/bscore",
    [string]$Compiler = "C:\devkitPro\devkitPPC\bin\powerpc-eabi-g++.exe"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if (-not (Test-Path -LiteralPath $Compiler -PathType Leaf)) {
    throw "Compiler not found: $Compiler"
}
$modulePath = (Resolve-Path (Join-Path $root $Module)).Path
$sourceRoot = (Resolve-Path (Join-Path $root "src")).Path
if (-not $modulePath.StartsWith($sourceRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw "Module must be under src/"
}
$moduleName = $modulePath.Substring($sourceRoot.Length + 1) -replace '[\\/]', '_'
$out = Join-Path $root ("build/wii/module-probe/" + $moduleName)
New-Item -ItemType Directory -Force -Path $out | Out-Null
Push-Location $root
try {
    $files = @(Get-ChildItem $modulePath -Recurse -Filter *.cpp | Sort-Object FullName)
    if ($files.Count -eq 0) { throw "No C++ sources found in $Module" }
    $results = foreach ($file in $files) {
        $relative = $file.FullName.Substring($modulePath.Length + 1)
        $stem = $relative -replace '[\\/]', '__' -replace '\.cpp$', ''
        $log = Join-Path $out ($stem + ".log")
        $obj = Join-Path $out ($stem + ".o")
        $ErrorActionPreference = "Continue"
        # Codex: make the Wii portability headers visible to standalone module probes.
        & $Compiler -std=gnu++17 -fno-exceptions -frtti -DGEKKO -DHW_RVL -Iinclude -Iplatform/wii -Iplatform/wii/compat -include platform/wii/compat/msvc_compat.h -fmax-errors=3 -c $file.FullName -o $obj *> $log
        $code = $LASTEXITCODE
        $ErrorActionPreference = "Stop"
        [pscustomobject]@{ File = $relative; Exit = $code }
    }
    $results | Export-Csv (Join-Path $out "results.csv") -NoTypeInformation
    $passed = @($results | Where-Object Exit -eq 0).Count
    $total = @($results).Count
    Write-Host "$Module : $passed/$total compiled"
    if ($passed -ne $total) { exit 1 }
} finally {
    Pop-Location
}
