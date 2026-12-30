param(
    [string]$Log = "build/wii/osreport.log"
)

$ErrorActionPreference = "Stop"
if (-not (Test-Path -LiteralPath $Log -PathType Leaf)) {
    Write-Error "Log não encontrado: $Log"
    exit 1
}

$content = Get-Content -LiteralPath $Log -Raw
$markers = @(
    "[M0] BOOT_OK",
    "[M1] COMPAT_OK",
    "[M2] HEADER_OK",
    "[M2] OS_OK",
    "[M0] FRAMES_10_OK"
)
$missing = @($markers | Where-Object { -not $content.Contains($_) })
if ($content.Contains("COMPAT_FAILED") -or $content.Contains("HEADER_FAILED") -or $content.Contains("OS_FAILED")) {
    Write-Host "Falha reportada pelo bootstrap."
    exit 1
}
if ($missing.Count -gt 0) {
    $missing | ForEach-Object { Write-Host "Marcador ausente: $_" }
    exit 1
}
Write-Host "Log aprovado: $Log"
exit 0
