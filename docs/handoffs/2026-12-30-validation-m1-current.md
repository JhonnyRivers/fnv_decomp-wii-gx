# Handoff — validação M1 e build (2026-12-30)

## Concluído nesta validação

- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_bscore.ps1` → exit 0, `bscore: 29/29 unidades compiladas`.
- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/bsmain` → exit 1, `src/bsmain : 7/10 compiled`. As três falhas são `bsmultiboundaabb_h_unit.cpp` (cabeçalho de intrinsics x86 e `altivec.h`), `queuedfiles.cpp` e `queuedfiles_o2_variant.cpp` (`windows.h`). Resultados e logs: `build/wii/module-probe/bsmain/results.csv` e logs adjacentes.
- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → exit 1, 177/202. O resultado confirma os 25 erros observados antes; exemplos: intrinsics SSE x86, `windows.h`, enums/tipos ausentes, referência a temporário e erros no conversor de imagem/material. Evidência detalhada em `build/wii/module-probe/gamebryo2.2_corelibs_nimain/results.csv` e logs adjacentes.
- Probes restantes: `src/bssystem` → 20/23, `src/bssystemutilities` → 12/13 e `src/gamebryo2.2/corelibs/nisystem` → 19/25; os três comandos retornaram exit 1. Totais iguais às rodadas anteriores. Os `results.csv` em `build/wii/module-probe/` listam as unidades que falharam.
- São compilações unitárias independentes. Não há link M1 nem prova de integração do motor.

## Último build e Dolphin

- `make -B -f Makefile.wii DEV_SD=1` → exit 1 antes de compilar: `c:\devkitPro\msys2\usr\bin\make.exe: *** fatal error - NtCreateDirectoryObject(...): 0xC0000022`.
- `build/fnv_wii.dol` existente continua sendo testável, mas não foi produzido por esse comando nesta sessão.
- `git log -1` registra HEAD `0b514590` (`Corrige validação de pixels GX no Dolphin`). `git status --short` mostra mudanças não commitadas em `main_wii.cpp`, `nif_scene.c`, `pal_world_static.c`, `run_dolphin.*`, scripts de teste e outros arquivos. Sem build reproduzível e hash de fontes, não associar o DOL existente ao worktree atual.

## Pendente / próximo passo

- Destravar o runtime MSYS2 ou prover um ambiente de build funcional e registrar hash do DOL produzido.
- Revalidar `bsmain`, depois `nimain`/`nisystem` e restantes; corrigir os bloqueios de Windows/SSE apenas no fluxo de implementação, não contar os probes isolados como motor integrado.
- Não marcar M1 como concluída sem build e link do motor completo.
