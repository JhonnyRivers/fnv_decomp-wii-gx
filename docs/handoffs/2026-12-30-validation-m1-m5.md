# Validação M1 e M5

Responsável: `@codex`, validação sem alterações de código, 2026-12-30.

## Concluído

- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_bscore.ps1` → exit 0, 29/29 unidades PowerPC compiladas; resultados em `build/wii/bscore-probe/results.csv`.
- `tools/wii_probe_module.ps1` confirmou: `src/bssystem` 20/23, `src/bssystemutilities` 12/13, `src/bsmain` 3/10, `src/gamebryo2.2/corelibs/nimain` 177/202 e `src/gamebryo2.2/corelibs/nisystem` 19/25. Os CSVs e logs estão em `build/wii/module-probe/`.
- `powershell -ExecutionPolicy Bypass -File tools/test_dolphin_m5.ps1 -Profile expanded` → exit 0; `INPUT_OK`, `DSP_ADPCM_OK`, `AUDIO_PCM_COMPLETE`, `FRAMES_10_OK`.
- `powershell -ExecutionPolicy Bypass -File tools/test_dolphin_m5.ps1 -Profile retail` → exit 0; mesmos marcadores.

## Pendente / bloqueado

- M1 continua bloqueada: os probes geram objetos isolados, com falhas distribuídas nos módulos; não houve compilação ou link do motor completo.
- M5 ainda não validou hot-plug real/emulado, desconexão, playback sustentado ou reprodução de áudio do jogo. A validação usa input sintético e tom DSP sintético.
- Build forçado continua sem validação nesta rodada: MSYS2 `make.exe` e Bash falham antes da execução com `NtCreateDirectoryObject(...): 0xC0000022`, descrito em `2026-12-30-validation-m4.md`.

## Próximo passo concreto

Restabelecer a execução do make/MSYS2 e repetir `make -B -f Makefile.wii`; depois, usar uma build atual para continuar a validação de integração do motor, hot-plug e áudio sustentado.
