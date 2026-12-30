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
- Continuação Codex: `nidevimageconverter.cpp` qualifica membros dependentes da classe base com `this->`; `nitextureeffect.h` usa `fnv_interlocked_compat.h` em `GEKKO`, sem declarar uma importação Windows incompatível. Sonda repetida → exit 1, 182/202 (antes 180/202); ambas as unidades agora compilam. Restam 20 falhas; CSV/logs atualizados em `build/wii/module-probe/gamebryo2.2_corelibs_nimain/`. Não foi gerado DOL nem executado Dolphin nesta rodada.
- Continuação Codex: `Data.h` e `PathingRequest.h` agora incluem as definições canônicas de `ActorValue::Index` e `PATHING_REQUEST_TYPE` em vez de enum forward declarations inválidas em GCC. A validação reexecutou `bscore` → 29/29; `nimain` segue 182/202, pois os dois header-unit probes avançam para erros de union com membros não triviais (`BSFaceGenManager` e `PathingRequest`). M1 não ganha unidades nesta alteração; os headers ficaram semanticamente definidos e a regressão em `bscore` não apareceu.
- Continuação Codex: `PathingRequest::PathingActorState` agora é membro direto, removendo um union/struct de um único campo sem alterar seu offset; a sonda confirmou `nismartpointer_h_unit.cpp` compilando. `nifixedstring_h_unit.cpp` mantém o include de `BSFaceGenManager.h` porque seu inline chama `GetFaceGenCoordinates`; após restaurar esse include, probe final `nimain` → 183/202 (exit 1), 19 falhas. Build DOL e Dolphin não executados nesta rodada.
- Continuação Codex: `niintegersextradata_ob1_variant.cpp` usa um `NiIntStreamEntryC kZero` nomeado somente sob `GEKKO`, resolvendo a referência não-const ao temporário sem modificar a expressão PC. Probe `nimain` repetido → exit 1, **184/202**; 18 falhas. CSV/logs em `build/wii/module-probe/gamebryo2.2_corelibs_nimain/`. DOL e Dolphin não foram executados nesta rodada.
- Continuação Codex: `nisourcecubemap.cpp` usa placement new de `<new>` em `GEKKO` ao inicializar a base `NiSourceTexture`; a definição inline legada de placement new fica no caminho PC. Probe repetido → exit 1, **185/202**; `nisourcecubemap.cpp` compila, restam 17 falhas. Evidência em `build/wii/module-probe/gamebryo2.2_corelibs_nimain/results.csv`; sem DOL/boot Dolphin.
- Continuação Codex: `nitristripsdata.cpp` trocou o include inexistente `nitristripsdata_types_NiTriStripsData.h` pelos headers canônicos que a variante da unidade já usa. Nova sonda → exit 1, **186/202**; `nitristripsdata.cpp` e `nisourcecubemap.cpp` compilam, 16 falhas restantes. CSV em `build/wii/module-probe/gamebryo2.2_corelibs_nimain/results.csv`. Sem build DOL/boot Dolphin.
- Continuação Codex: `nishaderfactory.cpp` declara explicitamente as especializações dos destructors do mapa antes de incluir/instanciar `NiShaderFactory`. A sonda seguinte → exit 1, **187/202**; `nishaderfactory.cpp` compila, 15 falhas restantes. Evidência: `build/wii/module-probe/gamebryo2.2_corelibs_nimain/results.csv`; sem DOL/boot Dolphin.
- Continuação Codex: o construtor auxiliar `FUN_00a69dd0_cls` de `nitexturingproperty.cpp`, que só definia a vtable PC e não tem referências fora da própria unidade, ficou restrito ao build PC. Wii usa o construtor/vtable canônicos de `NiTexturingProperty::Map`. Sonda → exit 1, **188/202**; `nitexturingproperty.cpp` compila, restam 14 falhas. Sem DOL/boot Dolphin.
- Revalidação de regressão após os headers compartilhados: `powershell -ExecutionPolicy Bypass -File tools/wii_probe_bscore.ps1` → exit 0, 29/29.

## Pendente

- M1 não está concluída: continuam falhando 14/202 unidades em `nimain`, 3/23 em `bssystem`, 1/13 em `bssystemutilities` e 6/25 em `nisystem`. Isso não comprova integração ou link do motor.
- Avaliar `FNV_VEC4_SCALAR=1` ao compilar unidades reais que usam operações `Vec4`; os probes atuais confirmam compilação e layouts por unidade, mas não equivalência funcional do motor.
- Seguir com as falhas restantes de Windows/SSE/templates em `nimain` e `nisystem`, depois montar um alvo de link integrado para o runtime.

## Resultado exato do último Dolphin

- Último Dolphin registrado nesta sessão: nenhum novo boot; permanece a evidência anterior da world fixture expanded aprovada e os logs real-data 4:3/expanded do mesmo DOL.
- Uma tentativa separada real-data retail 4:3 em UserDir novo parou em `[M2] DEV_SD_MOUNT_BEGIN` sem OSReport de erro subsequente. Os logs anteriores de 4:3 real-data expanded/retail são do mesmo hash de DOL e registram cena/pixel EFB válidos.

## Revalidação independente — 2026-12-30

- `make -B -f Makefile.wii DEV_SD=1` executado fora do sandbox → exit 0, sem warnings, gerou ELF/DOL. O DOL atual continua SHA-256 `CB532568FE6558B455B1F3441134A2AF017A36299F74B40BF8F5AE68D063A6AD`.
- `tools/test_dolphin_world.ps1 -Profile expanded` e `-Profile retail` passaram com esse DOL; ambos reportaram `DEV_SD_FIXTURE_OK`, `BSA_FIXTURE_OK`, `GX_EFB_PIXELS_OK center=0,38,0 corner=18,24,32`, `FRAMES_10_OK`.
- Probe atualizado após a alteração em `nimain/niviewerstrings.cpp`: `tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → 179/202, ainda 23 unidades com falha. M1 continua sem link completo do motor.
- Revalidação posterior após mais mudanças locais em `nimain`: `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → exit 1, 184/202. As 18 falhas estão no `build/wii/module-probe/gamebryo2.2_corelibs_nimain/results.csv`; nenhuma unidade isolada valida o link integrado.
- Nova revalidação após alterações em `nishaderfactory.cpp`, `nisourcecubemap.cpp` e `nitristripsdata.cpp`: probe `nimain` → exit 1, 187/202; 15 unidades falham no `results.csv` atual. M1 continua sem link integrado.
- Probes de continuidade repetidos: `bscore` 29/29, `bsmain` 10/10, `bssystem` 20/23, `bssystemutilities` 12/13, `nisystem` 19/25; mesmos totais observados anteriormente.
- Probe `nimain` repetido após alteração em `nitexturingproperty.cpp`: 188/202, 14 unidades falharam; lista íntegra no `build/wii/module-probe/gamebryo2.2_corelibs_nimain/results.csv`. Continua sem link integrado.
- Resultado delimitado: build bootstrap e fixture sintética SD são funcionais; renderização de assets reais no retail 16:9 segue inconclusiva e o caminho USB/HBC não foi exercitado.
