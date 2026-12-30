# tools/run_dolphin.ps1 — Native Windows Dolphin runner for fnv_decomp-wii-gx
param(
    [string]$Dol = "build/fnv_wii.dol",
    [ValidateSet("retail", "expanded")]
    [string]$Profile = "expanded",
    [int]$TimeoutSec = 10,
    [string]$UserDir = "build/wii/dolphin-user",
    [string]$LogOut = "build/wii/osreport.log",
    [int]$GdbPort = 0,
    [switch]$WithAudio,
    [switch]$DevSd,
    [string]$SdImage = "",
    [switch]$Gui,
    [string]$DolphinBin = ""
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $Dol)) {
    throw "DOL not found: $Dol"
}

if ([string]::IsNullOrWhiteSpace($DolphinBin)) {
    if ($env:DOLPHIN_BIN -and (Test-Path $env:DOLPHIN_BIN)) {
        $DolphinBin = $env:DOLPHIN_BIN
    } elseif (Test-Path "E:\Projetos-Vibe-Code\Wii\Dolphin-x64\Dolphin.exe") {
        $DolphinBin = "E:\Projetos-Vibe-Code\Wii\Dolphin-x64\Dolphin.exe"
    } elseif (Test-Path "E:\Games\Dolphin-x64\Dolphin.exe") {
        $DolphinBin = "E:\Games\Dolphin-x64\Dolphin.exe"
    } else {
        throw "Dolphin.exe not found. Pass -DolphinBin or set DOLPHIN_BIN."
    }
}

$DolAbs = (Resolve-Path $Dol).Path
$UserDirAbs = [System.IO.Path]::GetFullPath($UserDir)
$ConfigDir = Join-Path $UserDirAbs "Config"
$LogsDir = Join-Path $UserDirAbs "Logs"
$LogOutAbs = [System.IO.Path]::GetFullPath($LogOut)

New-Item -ItemType Directory -Force -Path $ConfigDir, $LogsDir, (Split-Path -Parent $LogOutAbs) | Out-Null

$DolphinLog = Join-Path $LogsDir "dolphin.log"
if (Test-Path $DolphinLog) { Remove-Item -Force $DolphinLog }

$MemSection = if ($Profile -eq "expanded") {
    "RAMOverrideEnable = True`r`nMEM1Size = 0x04000000`r`nMEM2Size = 0x08000000"
} else {
    "RAMOverrideEnable = False"
}

# GDBPort MUST be under [General], NOT [Core]
$GdbLine = if ($GdbPort -gt 0) { "GDBPort = $GdbPort" } else { "" }
# Dolphin 2612 requires Interpreter/debug mode for reliable GDB breakpoint hits
$GdbCoreFlags = if ($GdbPort -gt 0) { "`r`nEnableDebugging = True`r`nCPUCore = 0" } else { "" }
$DspBackend = if ($WithAudio) { "" } else { "Backend = No Audio Output" }
$DevSdLine = if ($DevSd) { "WiiSDCard = True" } else { "" }
$SdImageLine = if ($SdImage) {
    if (-not (Test-Path -LiteralPath $SdImage -PathType Leaf)) { throw "SD image not found: $SdImage" }
    "WiiSDCardPath = $((Resolve-Path -LiteralPath $SdImage).Path)"
} else { "" }

@"
[General]
$GdbLine
$SdImageLine
[Core]
$MemSection$GdbCoreFlags
$DevSdLine
[DSP]
$DspBackend
[Interface]
ConfirmStop = False
PauseOnFocusLost = False
[Analytics]
Enabled = False
PermissionAsked = True
"@ | Set-Content -Path (Join-Path $ConfigDir "Dolphin.ini") -Encoding ASCII

@"
[Options]
Verbosity = 5
WriteToConsole = True
WriteToFile = True
WriteToWindow = False
[Logs]
OSREPORT = True
OSREPORT_HLE = True
GDB_STUB = True
BOOT = True
"@ | Set-Content -Path (Join-Path $ConfigDir "Logger.ini") -Encoding ASCII

$ArgsList = @()
if (-not $Gui) { $ArgsList += "-b" }
if ($GdbPort -gt 0) { $ArgsList += "-d" }
$ArgsList += "-u", $UserDirAbs, "-e", $DolAbs, "--config=Logger.Logs.OSREPORT_HLE=True"
if (-not $WithAudio) {
    $ArgsList += "--config=Dolphin.DSP.Backend=No Audio Output"
}

Write-Host "[run_dolphin] bin=$DolphinBin profile=$Profile timeout=${TimeoutSec}s dol=$DolAbs"
if ($GdbPort -gt 0) {
    Write-Host "[run_dolphin] GDB stub enabled at localhost:$GdbPort (1 client per boot)"
}

$Proc = Start-Process -FilePath $DolphinBin -ArgumentList $ArgsList -PassThru
if ($TimeoutSec -gt 0) {
    $Exited = $Proc.WaitForExit($TimeoutSec * 1000)
    if (-not $Exited) {
        try { $Proc.Kill() } catch {}
        $Proc.WaitForExit()
    }
} else {
    $Proc.WaitForExit()
}

if (Test-Path $DolphinLog) {
    Copy-Item -Force $DolphinLog $LogOutAbs
    Write-Host "--- DOLPHIN LOG ---"
    Get-Content $LogOutAbs
} else {
    Write-Warning "No dolphin.log generated at $DolphinLog"
}
