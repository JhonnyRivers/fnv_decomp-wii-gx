#!/usr/bin/env bash
# tools/run_dolphin.sh — Automated Dolphin runner for fnv_decomp-wii-gx
# Supports retail (24/64 MB) and expanded (Dolphin RAM override) profiles,
# isolated user-dir, OSReport file logging, and optional GDB stub.
set -euo pipefail

DOL="build/fnv_wii.dol"
PROFILE="expanded"
TIMEOUT_SEC=10
USER_DIR="build/wii/dolphin-user"
LOG_OUT="build/wii/osreport.log"
GDB_PORT=""
NO_AUDIO=1
HEADLESS=1

usage() {
  cat <<EOF
Usage: $0 [options]
  --dol <path>          Path to .dol (default: build/fnv_wii.dol)
  --profile <mode>      retail | expanded (default: expanded)
  --timeout <sec>       Kill Dolphin after N seconds, 0 = no timeout (default: 10)
  --user-dir <dir>      Isolated Dolphin user dir (default: build/wii/dolphin-user)
  --log <file>          Copy Dolphin log output to file (default: build/wii/osreport.log)
  --gdb [port]          Enable GDB stub on [General] GDBPort (default: 2159)
  --with-audio          Keep audio backend enabled
  --gui                 Do not pass -b (batch mode)
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --dol) DOL="$2"; shift 2 ;;
    --profile) PROFILE="$2"; shift 2 ;;
    --timeout) TIMEOUT_SEC="$2"; shift 2 ;;
    --user-dir) USER_DIR="$2"; shift 2 ;;
    --log) LOG_OUT="$2"; shift 2 ;;
    --gdb)
      if [[ $# -ge 2 && "$2" =~ ^[0-9]+$ ]]; then
        GDB_PORT="$2"; shift 2
      else
        GDB_PORT="2159"; shift
      fi
      ;;
    --with-audio) NO_AUDIO=0; shift ;;
    --gui) HEADLESS=0; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown argument: $1" >&2; usage; exit 1 ;;
  esac
done

if [[ ! -f "$DOL" ]]; then
  echo "ERROR: DOL not found: $DOL" >&2
  exit 1
fi

find_dolphin() {
  if [[ -n "${DOLPHIN_BIN:-}" && -x "$DOLPHIN_BIN" ]]; then
    echo "$DOLPHIN_BIN"; return
  fi
  for cand in \
    dolphin-emu-nogui \
    dolphin-emu \
    "/e/Projetos-Vibe-Code/Wii/Dolphin-x64/Dolphin.exe" \
    "E:/Projetos-Vibe-Code/Wii/Dolphin-x64/Dolphin.exe"; do
    if command -v "$cand" >/dev/null 2>&1; then
      command -v "$cand"; return
    fi
    if [[ -f "$cand" ]]; then
      echo "$cand"; return
    fi
  done
  echo ""
}

DOLPHIN="$(find_dolphin)"
if [[ -z "$DOLPHIN" ]]; then
  echo "ERROR: Dolphin binary not found. Set DOLPHIN_BIN." >&2
  exit 1
fi

mkdir -p "$USER_DIR/Config" "$USER_DIR/Logs" "$(dirname "$LOG_OUT")"
rm -f "$USER_DIR/Logs/dolphin.log"

# Memory profile: retail (24 MB MEM1 / 64 MB MEM2) vs expanded (64 MB MEM1 / 128 MB MEM2)
if [[ "$PROFILE" == "expanded" ]]; then
  MEM_SECTION=$'RAMOverrideEnable = True\nMEM1Size = 0x04000000\nMEM2Size = 0x08000000'
elif [[ "$PROFILE" == "retail" ]]; then
  MEM_SECTION=$'RAMOverrideEnable = False'
else
  echo "ERROR: Invalid --profile '$PROFILE' (expected retail or expanded)" >&2
  exit 1
fi

GDB_LINE=""
GDB_CORE_FLAGS=""
if [[ -n "$GDB_PORT" ]]; then
  # GDBPort MUST live under [General], not [Core]
  GDB_LINE="GDBPort = ${GDB_PORT}"
  # Dolphin 2612 requires Interpreter/debug mode for reliable GDB breakpoint hits
  GDB_CORE_FLAGS=$'\nEnableDebugging = True\nCPUCore = 0'
fi

AUDIO_CONF=()
if [[ "$NO_AUDIO" -eq 1 ]]; then
  AUDIO_CONF=("--config=Dolphin.DSP.Backend=No Audio Output")
fi

cat > "$USER_DIR/Config/Dolphin.ini" <<EOF
[General]
${GDB_LINE}
[Core]
${MEM_SECTION}${GDB_CORE_FLAGS}
[DSP]
Backend = No Audio Output
[Interface]
ConfirmStop = False
PauseOnFocusLost = False
[Analytics]
Enabled = False
PermissionAsked = True
EOF

cat > "$USER_DIR/Config/Logger.ini" <<EOF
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
EOF

CMD=("$DOLPHIN")
if [[ "$HEADLESS" -eq 1 && "$(basename "$DOLPHIN")" != *nogui* ]]; then
  CMD+=("-b")
fi
if [[ -n "$GDB_PORT" && "$(basename "$DOLPHIN")" != *nogui* ]]; then
  CMD+=("-d")
fi
CMD+=("-u" "$USER_DIR" "-e" "$DOL" "--config=Logger.Logs.OSREPORT_HLE=True" "${AUDIO_CONF[@]}")

echo "[run_dolphin] bin=$DOLPHIN profile=$PROFILE timeout=${TIMEOUT_SEC}s dol=$DOL"
if [[ -n "$GDB_PORT" ]]; then
  echo "[run_dolphin] GDB stub enabled at localhost:${GDB_PORT} (1 client per boot)"
fi

set +e
if [[ "$TIMEOUT_SEC" -gt 0 ]] && command -v timeout >/dev/null 2>&1; then
  timeout "${TIMEOUT_SEC}s" "${CMD[@]}" > "$LOG_OUT" 2>&1
  RC=$?
  # 124 means timeout expired cleanly (normal for non-exiting DOLs)
  if [[ "$RC" -eq 124 ]]; then RC=0; fi
else
  "${CMD[@]}" > "$LOG_OUT" 2>&1
  RC=$?
fi
set -e

if [[ -f "$USER_DIR/Logs/dolphin.log" ]]; then
  cp "$USER_DIR/Logs/dolphin.log" "$LOG_OUT.dolphin.log"
  cat "$USER_DIR/Logs/dolphin.log"
fi

echo "[run_dolphin] exit=$RC log=$LOG_OUT"
exit "$RC"
