# Validação M4 — Cena Sintética GX

Responsável: `@codex`, validação sem alterações de código, 2026-12-30.

## Concluído

- `powershell -ExecutionPolicy Bypass -File tools/test_dolphin_world.ps1 -Profile expanded` → exit 0.
- `powershell -ExecutionPolicy Bypass -File tools/test_dolphin_world.ps1 -Profile retail` → exit 0.
- Ambos os logs (`build/wii/world-test-expanded.log` e `build/wii/world-test-retail.log`) registram `BSA_FIXTURE_OK`, `STATIC_REFERENCE_FIXTURE_OK`, `CAMERA_OK`, `GX_EFB_PIXELS_OK center=0,38,0 corner=18,24,32` e `FRAMES_10_OK`.
- `tools/test_dolphin_gx.ps1 -Profile expanded` passou com `GX_EFB_PIXELS_OK center=255,255,255 corner=0,0,0` e `FRAMES_10_OK` em `build/wii/gx-expanded.log`.
- A falha `GX_EFB_PIXELS_FAILED` observada em tentativa anterior não se reproduziu nos testes de cena completos.

## Pendente / bloqueado

- Build forçado não pôde ser revalidado. Tanto o Git Bash quanto `C:\devkitPro\msys2\usr\bin\make.exe` encerraram antes de executar o make com `fatal error - NtCreateDirectoryObject(\\BaseNamedObjects\\msys-2.0S5-3eef2574ae013b19): 0xC0000022`.
- `git status` também não foi executado: o Git de MSYS2 falhou com o mesmo erro. Nenhum arquivo de código foi editado; os scripts atualizaram logs e fixtures em `build/wii/`.
- Renderização de geometria real do jogo, captura visual, menu e gameplay continuam sem validação.

## Próximo passo concreto

Reexecutar o build com um ambiente Git/MSYS2 funcional. Depois carregar dados reais fornecidos pelo jogador e validar a cena real no Dolphin, incluindo captura visual.
