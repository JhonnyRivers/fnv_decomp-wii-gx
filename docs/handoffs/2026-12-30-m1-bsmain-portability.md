# Handoff — M1 portability em bsmain

Responsável `@codex`, branch `main`, 2026-12-30.

## Concluído

- `QueuedChildren.h` e `QueuedParents.h` agora incluem `BSSimpleArray.h` e `NiPointer.h` diretamente, sem importar o grafo de iluminação D3D de `ShadowSceneLight.h`.
- `QueuedFile.h` importa a enumeração definida por `MEM_CONTEXT.h` em vez de tentar encaminhar uma enumeração não scoped.
- `queuedfiles.cpp` inclui `windows.h` só no host Windows e reutiliza `fnv_interlocked_compat.h` no Wii.
- `Vec4.h` declara `__m128` opaco com sintaxe GNU no modo escalar. `Makefile.wii` e `tools/wii_probe_module.ps1` definem `FNV_VEC4_SCALAR=1`.

## Evidência de compilação

- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/bsmain` → exit 0, 10/10 unidades PowerPC (antes 7/10). `build/wii/module-probe/bsmain/results.csv`.
- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_bscore.ps1` → exit 0, 29/29.
- Com a nova flag escalar, `nimain` → 178/202 (antes 177/202); `bssystem` 20/23; `bssystemutilities` 12/13; `nisystem` 19/25. Os probes produzem objetos isolados, sem link de dependências.
- Build do bootstrap `make -B -f Makefile.wii DEV_SD=1` → exit 0 sem warnings. `tools/test_dolphin_world.ps1 -Profile expanded` → `World GX validation passed (expanded)`.
- DOL resultante: SHA-256 `CB532568FE6558B455B1F3441134A2AF017A36299F74B40BF8F5AE68D063A6AD`.
- Continuação Codex: `niviewerstrings.cpp` inclui `<stddef.h>` para declarar `size_t`. `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → exit 1, 179/202 unidades (antes 178/202); CSV e logs em `build/wii/module-probe/gamebryo2.2_corelibs_nimain/`. Permanecem 23 falhas; isso é compilação isolada, não integração do motor.
- Continuação Codex: `include/fnv_asm_helpers.h` usa `sinf`/`cosf` e `lrintf` sob `GEKKO`, preservando as instruções x87 no build PC. Nova sondagem `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → exit 1, 180/202 (antes 179/202); `console/nimatrix3.cpp` agora compila. Permanecem 22 falhas, registradas no mesmo CSV/logs. O resultado só comprova compilação isolada da unidade.

## Pendente

- M1 não está concluída: continuam falhando 22/202 unidades em `nimain`, 3/23 em `bssystem`, 1/13 em `bssystemutilities` e 6/25 em `nisystem`. Isso não comprova integração ou link do motor.
- Avaliar `FNV_VEC4_SCALAR=1` ao compilar unidades reais que usam operações `Vec4`; os probes atuais confirmam compilação e layouts por unidade, mas não equivalência funcional do motor.
- Seguir com as falhas restantes de Windows/SSE/templates em `nimain` e `nisystem`, depois montar um alvo de link integrado para o runtime.

## Resultado exato do último Dolphin

- Último Dolphin registrado nesta sessão: nenhum novo boot; permanece a evidência anterior da world fixture expanded aprovada e os logs real-data 4:3/expanded do mesmo DOL.
- Uma tentativa separada real-data retail 4:3 em UserDir novo parou em `[M2] DEV_SD_MOUNT_BEGIN` sem OSReport de erro subsequente. Os logs anteriores de 4:3 real-data expanded/retail são do mesmo hash de DOL e registram cena/pixel EFB válidos.

## Revalidação independente — 2026-12-30

- `make -B -f Makefile.wii DEV_SD=1` executado fora do sandbox → exit 0, sem warnings, gerou ELF/DOL. O DOL atual continua SHA-256 `CB532568FE6558B455B1F3441134A2AF017A36299F74B40BF8F5AE68D063A6AD`.
- `tools/test_dolphin_world.ps1 -Profile expanded` e `-Profile retail` passaram com esse DOL; ambos reportaram `DEV_SD_FIXTURE_OK`, `BSA_FIXTURE_OK`, `GX_EFB_PIXELS_OK center=0,38,0 corner=18,24,32`, `FRAMES_10_OK`.
- Probe atualizado após a alteração em `nimain/niviewerstrings.cpp`: `tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → 179/202, ainda 23 unidades com falha. M1 continua sem link completo do motor.
- Resultado delimitado: build bootstrap e fixture sintética SD são funcionais; renderização de assets reais no retail 16:9 segue inconclusiva e o caminho USB/HBC não foi exercitado.
