# PROGRESS.md — Painel de Status (`fnv_decomp-wii-gx`)

Legenda obrigatória:
- `[ ]` **TODO** — não iniciado
- `[~]` **IN_PROGRESS** — em andamento (`@agent-id`, branch/worktree, data)
- `[x]` **DONE** — concluído (compila + passou no critério de validação com evidência registrada)
- `[!]` **BLOCKED** — bloqueado (descrever bloqueio exato e erro/log)

> **Regra:** nenhuma tarefa pode ser marcada como `[x]` sem evidência (comando, saída de `OSReport`, log/captura do Dolphin ou hash de commit).

---

## Macro-Fase A — "Make It Run" (Dolphin com Memória Expandida OK)

- `[x]` **M0 — Infraestrutura, Docs e Harness de Teste** (`@gemini-helium-m0`, branch `main`, 2026-12-29)
  - Escopo: `AGENTS.md`, `PROGRESS.md`, `docs/adr/ADR-0001`, `docs/adr/ADR-0002`, `docs/handoffs/`, `Makefile.wii`, `platform/wii/boot/main_wii.cpp`, `tools/run_dolphin.sh`, `tools/run_dolphin.ps1`, `tools/gdb_verify.py`.
  - Critério de DONE: `.dol` mínimo faz boot no Dolphin, imprime `BOOT_OK` via `OSReport` e símbolos são resolvidos no GDB.
  - Evidência:
    - Build: `make -f Makefile.wii` → `exit 0` (`devkitPPC` 16.2.0, `libOGC` Release `'v3.2.1'`, sem warnings), gerando `build/fnv_wii.elf`, `build/fnv_wii.dol`, `build/fnv_wii.map`.
    - Dolphin 2612 (`expanded`): `tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 6` → `OSREPORT`: `[M0] BOOT_OK`, `[M0] FRAMES_10_OK`, `MEM1 Arena: 62.41 MiB [0x80197000 - 0x84000000]`, `MEM2 Arena: 127.67 MiB [0x90000800 - 0x97fab780]`, `Tuxedo KThread: 0x800ce5c8 prio=0x3f OK`, `aspect=16:9`.
    - Dolphin 2612 (`retail`): `tools/run_dolphin.ps1 -Profile retail -TimeoutSec 5` → `OSREPORT`: `[M0] BOOT_OK`, `[M0] FRAMES_10_OK`, `MEM1 Arena: 22.41 MiB [0x80197000 - 0x81800000]`, `MEM2 Arena: 53.79 MiB [0x90000800 - 0x935cb780]`.
    - GDB Stub: `tools/gdb_verify.py --elf build/fnv_wii.elf --port 2159` (com `EnableDebugging = True`, `CPUCore = 0`, `-d`) → `exit 0`, `GDB_VERIFY_OK`: stop inicial em `0x80003f00 (__app_start)`, breakpoint em `0x800045a8 (fnv_wii_m0_heartbeat @ main_wii.cpp:26)`, `LR=0x800043f0 (main @ main_wii.cpp:141)`.
    - Handoff: [docs/handoffs/2026-12-29-m0-bootstrap.md](docs/handoffs/2026-12-29-m0-bootstrap.md).

- `[~]` **M1 — Adaptação de Compilação C++ / Endianness / Convenções MSVC** (`@codex`, branch `feat/m1-nimain-wii`, worktree `.worktrees/m1-nimain-wii`, 2026-12-30)
  - Escopo: macros de neutralização MSVC (`__thiscall`, `__fastcall`, `__stdcall`, `__declspec`, `__forceinline`), fallbacks portáveis para intrinsics x86/SSE/x87, auditoria e ADR de *byte-swap* big-endian (`.esm/.bsa/.nif/.kf/.dds` e saves).
  - Critério de DONE: módulos core do jogo e Gamebryo compilam sem erros para PowerPC EABI.
  - Concluído em branch: `ADR-0003-endianness-byteswap-strategy.md`, `msvc_compat.h`, `endian_wii.h`, `x86_intrinsics_compat.h`, `test_compat.cpp` (`rc=0`, sem warnings).
  - Histórico do handoff anterior: renomear `main`→`fnv_wii_m1_compat_selftest` em `test_compat.cpp`, integrar no `Makefile.wii` e testar no Dolphin + probe contra `src/bscore/`. Pausado por `FreeUsageLimitError` (OpenCode, `retryAfterMs=4169000` ~69 min) e `429/502` em `freellmapi`.

  - Integração parcial em `main` por `@codex` (2026-12-30) concluída. Self-test renomeado e chamado no boot; helpers e ADR-0003 integrados.
  - Evidência: `make -B -f Makefile.wii` → exit 0. Dolphin expanded e retail, 8 s → `[M1] COMPAT_OK`, `[M0] FRAMES_10_OK`.
  - Bloqueio atual: sondagem PowerPC de `src/bscore/*.cpp` com `-Iinclude -include platform/wii/compat/msvc_compat.h -fsyntax-only` → exit 1. Exemplos: enums sem declaração válida, agregados com construtores e `windows.h` ausente. Log local em `build/wii/bscore-probe.log`.

  - Avanço M1 em 2026-12-30 por `@codex` em `main`. Substituídas declarações de enums por includes existentes, adaptados os includes de templates para GCC e o armazenamento de tipos de arquivo no Wii. Layout de `PathingAvoidNode` verificado por `static_assert`.
  - Evidência: `powershell -ExecutionPolicy Bypass -File tools/wii_probe_bscore.ps1` → 21/29 unidades compiladas em objetos PowerPC, exit 1. Resultados e logs em `build/wii/bscore-probe/`. O build do bootstrap passou com `make -B -f Makefile.wii` (exit 0).
  - Pendentes: 8 unidades de bscore com erros de templates, tipos e I/O. A sondagem compila separadamente e ainda não valida link do motor.

  - Rodada M1 de 2026-12-30 por `@codex` em `main`. `tools/wii_probe_bscore.ps1` compilou 29/29 unidades PowerPC, exit 0. Ajustados tipos de arquivo, templates, declarações e adaptações de atomics.
  - Sondagem adicional com `tools/wii_probe_module.ps1` compilou `bssystem` 20/23, `bssystemutilities` 12/13, `bsmain` 3/10, `nimain` 152/202 e `nisystem` 19/25. Resultados por unidade em `build/wii/module-probe/`.
  - M1 permanece bloqueada por APIs Windows, propriedades MSVC, SSE e outras diferenças de C++. As sondagens geram objetos independentes. O motor completo ainda não foi compilado ou ligado.
  - Build do bootstrap `make -B -f Makefile.wii` → exit 0. Dolphin expanded → `COMPAT_OK`, `HEADER_OK`, `OS_OK`, `FRAMES_10_OK`.
  - Rodada Codex de 2026-12-30: adaptados atributos MSVC, construção por placement new, templates e includes de Gamebryo. `tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` compilou 177/202 unidades. A ligação do motor completo continua pendente.
  - Avanço Codex: o probe de `nimain` compilou 192/202 unidades PowerPC. Corrigidos o caminho de includes do probe, placement new e linkage de Interlocked, um `goto` incompatível com GCC, nomes C++ dependentes, declarações duplicadas, a unidade órfã `NiTriStripsData` e helpers x87 com fallback Wii.
  - Build integrado `make -B -f Makefile.wii` na worktree → exit 0, gerando `build/fnv_wii.dol`. Ainda falham 10 unidades por layouts não portáveis (`BSFaceGenManager`, `NiSkinData`), especialização de template, declarations/enum/header e símbolo sem tipo em `NiTexturingProperty`. Evidência e próximo passo em `docs/handoffs/2026-12-30-m1-nimain.md`.
  - Continuação Codex: `tools/wii_probe_module.ps1 -Module src/gamebryo2.2/corelibs/nimain` → `196/202 compiled`. Incluídos headers de enum completos em `IOTask`, `TESTopicInfo`, `InventoryChanges`, `PathingRequest` e `QueuedFile`; corrigida declaração incompleta do símbolo de vtable `DAT_0109c4c4`. `make -B -f Makefile.wii` → exit 0, linkado `build/fnv_wii.dol`.
  - Restam seis unidades: `nifixedstring_h_unit`, `nishaderfactory`, `niskindata`, `niskininstance`, `nismartpointer_h_unit` e `nitlargearray_h_unit`. O probe é de objetos isolados; o alvo integrado ainda é o bootstrap, não a ligação completa do motor. Handoff atualizado em `docs/handoffs/2026-12-30-m1-nimain.md`.
  - Probe M1 adicional (2026-12-30): `nimain` 202/202; `fallout_shared/facegen` 6/13 após incluir enums completos em `BSFaceGenKeyframe` e `TESRace`. Restam erros em `BSFaceGenAnimationData`, `BaseProcess`, construtores em `bsfacegenmanager.cpp`, união em `BSFaceGenModelExtraData`, exceções e especializações tardias em `FaceGenMatrix`. Handoff: `docs/handoffs/2026-12-30-m1-nimain.md`.
  - Continuação Codex (2026-12-30): probes `nimain` 202/202, `facegen` 13/13, `bscore` 29/29, `bssystemutilities` 13/13, `bssystem` 23/23, `nisystem` 25/25 e `bsmain` 10/10 (todos exit 0). Em `threadsafestructures.inl`, declaração explícita prévia da especialização eliminou a instanciação prematura.
  - Build da worktree: `make -B -f Makefile.wii` → exit 0, gerou ELF e DOL. Dolphin expanded e retail, timeout 8 s → `[M0] BOOT_OK`, `[M1] COMPAT_OK`, `[M0] FRAMES_10_OK`. O boot também registrou `[M4] GX_EFB_PIXELS_FAILED center=0,0,0 corner=0,0,0` nos dois perfis; encaminhar à validação M4.
  - M1 permanece `[~]`: probes são compilações unitárias isoladas e o alvo integrado não linka o motor completo. Handoff atualizado em `docs/handoffs/2026-12-30-m1-nimain.md`.
  - Sondagem de módulos adjacentes: `nicollision` avançou de 26/30 para 30/30 e `bshavok` de 9/14 para 14/14 (exit 0 em ambos). `nianimation` 109/129 e `niparticle` 60/73 permanecem pendentes; seus logs estão em `build/wii/module-probe/`.
  - Codex ajustou wrappers de física, membros herdados em templates Havok, overlays de bounding volumes, rvalues em traversals e fallbacks SSE escalares. A validação M1 ainda não cobre link completo do motor.
  - Continuação Codex: probes `niparticle` 73/73 e `nianimation` 129/129, ambos exit 0. Módulos Fallout adjacentes: `bsmenu` 24/30, `bsaudio` 10/11 e `fallout_shared/magic` 16/20 (exit 1). `make -B -f Makefile.wii` → exit 0, gerando `build/fnv_wii.elf` e `build/fnv_wii.dol`. M1 segue `[~]` porque os probes são isolados e o link completo do motor e boot do código atualizado ainda faltam. Handoff: `docs/handoffs/2026-12-30-m1-nimain.md`.
  - Atualização Codex em 2026-12-30: `bsmenu` 30/30, `bsaudio` 11/11, `fallout_shared/magic` 20/20, `bsshader` 106/106, `fallout/dialogue` 4/4, `fallout/audio` 6/6, `fallout_shared/sky` 11/11, `fallout_shared/tempeffects` 9/9 e `fallout_shared/speedtree` 11/11 (probes exit 0).
  - `fallout_shared/pathfinding` concluído no probe isolado: `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/fallout_shared/pathfinding` → 64/64, exit 0. Corrigidos temporários por referência, acesso a overlays PathingSolution e retenção/liberação explícita de `NavMeshPtr`.
  - `fallout/misc` passou 35/35: `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/fallout/misc` → exit 0. O ramo screenshot GEKKO compila e retorna nulo porque o readback antigo usa D3D9; captura GX segue necessária para funcionalidade.
  - `fallout/interface` avançou para 55/87 no probe PowerPC. `TraitMenu` agora usa o `PerkListBox` ativo diretamente sob GEKKO, e os acessos aos aliases `list`, `list54` e `kList` foram consolidados em `box`; unidade `traitmenu.cpp` compilou. Junto aos overlays de Inventory/Barter/Repair/Credits, oito unidades passaram desde 47/87. Restam menus, `__if_exists`, temporários por referência e intrinsics; logs em `build/wii/module-probe/fallout_interface/`.
  - Build integrado mais recente, após as alterações Misc: `make -B -f Makefile.wii` → exit 0. Dolphin expanded e retail foram executados sequencialmente na validação imediatamente anterior e passaram com `[M0] BOOT_OK`, `[M1] COMPAT_OK`, `[M0] FRAMES_10_OK`; ambos também registraram `[M4] GX_EFB_PIXELS_FAILED center=0,0,0 corner=0,0,0`.
- `[~]` **M2 — Camada PAL Base (`PAL_OS`, `PAL_Memory`, `PAL_FS`)** (`@codex`, branch `main`, 2026-12-30)
  - Escopo: `PAL_OS` sobre Tuxedo (`libogc` 3.x), `PAL_Memory` estilo NVHR separando MEM1/MEM2 com telemetria e modo debug expandido, `PAL_FS` POSIX/`libfat`/`libdvm` para HDD USB 2.0 (IOS58).
  - Critério de DONE: teste automatizado lê/faz parse de `.esm`/`.bsa` de teste no Dolphin e imprime métricas de memória sem leaks/crashes.
  - Concluído em branch: `ADR-0004-pal-memory-and-fs.md`, `pal_os.h`, `pal_os.c` (`rc=0`, 15 símbolos `pal_*` verificados via `nm`), `pal_memory.h`, `pal_fs.h`.
  - Bloqueio/Pendente: faltam `pal_memory.c`, `pal_fs.c` e `test_pal_base.c` (dois stubs de 850B foram descartados pelo coordenador). Pausado por `FreeUsageLimitError` (OpenCode ~69 min) e `429/502` em `freellmapi`.

  - Integração parcial em `main` por `@codex` (2026-12-30) concluída. PAL_OS e detecção de cabeçalhos TES4/BSA integrados; testes usam bytes sintéticos.
  - Evidência: `make -B -f Makefile.wii` → exit 0. Dolphin expanded e retail, 8 s → `[M2] HEADER_OK`, `[M2] OS_OK`, `[M0] FRAMES_10_OK`.
  - Pendente: implementar `pal_memory.c` e restante de `pal_fs.c`, testar arquivos em dispositivo e métricas de memória sem vazamentos. A validação de arquivos reais e arenas ainda não ocorreu.
  - Avanço Codex em 2026-12-30: arenas com alinhamento, coalescência e métricas; leitura FAT USB, montagem SD opcional para desenvolvimento e leitor de registros TES4/GRUP com limites.
  - Evidência: `[M2] MEMORY_OK`, `[M2] FILESYSTEM_OK` no Dolphin. Imagem FAT16 sintética → `[M2] DEV_SD_FIXTURE_OK` em `build/wii/records-sd.log`. Ainda falta testar dados reais fornecidos pelo jogador e integrar os registros ao motor.
  - Codex integrou leitura indexada de BSA v104, descompressão zlib de BSA e registros TES4 e resolução inicial de referências estáticas por célula. A imagem FAT16 sintética registrou `BSA_FIXTURE_OK` e `STATIC_REFERENCE_FIXTURE_OK` em `build/wii/world-cell-gx.log`.
- `[!]` **M3 — `PAL_Math` (Otimizada para Broadway)** (`@opencode/*`, branch `feat/m3-pal-math`, worktree `.worktrees/m3-pal-math`, 2026-12-29)
  - Escopo: API base em C `-O3`; Paired Singles para matrizes 4×4 (2.29x), FP em lote (1.64x) e Vec4 FMA (1.21x); Assembly seletivo para transformações 3D em lote (1.15x).
  - Critério de DONE: testes unitários no Dolphin confirmam equivalência numérica e benchmark reproduz ganhos sobre C `-O2`.
  - Concluído em branch: `pal_math.h` (`rc=0`).
  - Bloqueio/Pendente: faltam `pal_math_c.c`, `pal_math_ps.c`, `pal_math_asm.S` e `test_pal_math.c`. Pausado por `FreeUsageLimitError` (OpenCode ~69 min) e `429/502` em `freellmapi`.

- `[~]` **M4 — Renderizador Mínimo `NiDX9` → GX/TEV (480p, 4:3 e 16:9)** (`@codex`, branch `main`, 2026-12-30)
  - Escopo: backend GX nativo; remoção de shaders HLSL e bump/glow/cubemaps (`_n.dds`, `_g.dds`); TEV 1–4 estágios (difusa + iluminação por vértice + névoa); 480p, 4:3 e 16:9 via `CONF_GetAspectRatio()`.
  - Critério de DONE: renderizar geometria real do jogo (menu ou interior inicial) no Dolphin sem hangs de GX/FIFO, com captura de frame validada.
  - Codex integrou backend GX com triângulos indexados, textura, cor por vértice e névoa, além de ponte para `NiTriShapeData`.
  - Evidência: `tools/test_dolphin_gx.ps1` em expanded e retail → `GX_EFB_PIXELS_OK` com geometria sintética `NiPoint3`. Logs em `build/wii/gx-expanded.log` e `gx-retail.log`.
  - Codex adicionou leitura de índice NIF e de geometria estática, além de travessia de `NiNode`/`BSFadeNode` e `NiTriShape` com transformações hierárquicas. A cena sintética em FAT16 passou no Dolphin expanded com `NIF_INDEX_FIXTURE_OK` e `GX_EFB_PIXELS_OK` em `build/wii/scene-graph-gx.log`.
  - Pendente: carregar e renderizar geometria real do jogo, integrar a cena e validar 4:3 e 16:9 com captura.
  - Codex adicionou leitura de NiTriStrips e conversão de texturas DDS DXT1/3/5 para formatos GX. `tools/test_dolphin_world.ps1` passou nos perfis expanded e retail com duas referências sintéticas, `GX_EFB_PIXELS_OK center=0,38,0 corner=18,24,32` e `FRAMES_10_OK`. Logs em `build/wii/world-test-expanded.log` e `world-test-retail.log`.
  - O teste habilita acesso EFB e cópias imediatas no perfil isolado do Dolphin. A rotina de desenho de cena usa temporariamente `O0` para evitar uma parada observada com otimização. A geometria real do jogo continua pendente de validação.

- `[~]` **M5 — Subsistema de Áudio e Controles Completos da Wii** (`@codex`, branch `main`, 2026-12-30)
  - Escopo: `PAL_Audio` sobre `aesndlib` (DSP-ADPCM, até 32 vozes); `PAL_Input` com hot-plug para Wii Remote + Nunchuk (IR), MotionPlus, Classic Controller / Pro, GameCube (`PAD`) e Wii Remote horizontal.
  - Critério de DONE: smoke test no Dolphin valida troca de input e reprodução de áudio sem stalls.
  - Preparação inicial por Codex (2026-12-30): interfaces `pal_audio.h` e `pal_input.h` criadas; validação sintática C PowerPC passou. Implementações e smoke test pendentes.
  - Avanço por Codex: backend WPAD/PAD com estados de conexão, bordas de botões, IR, analógicos e leituras MotionPlus; backend AESND para PCM mono/estéreo com até 32 vozes e liberação após conclusão.
  - Codex adicionou decodificação mono DSP-ADPCM para PCM, com validação de cabeçalho, limites, preditores e histórico. O smoke test reproduz um tom sintético decodificado.
  - Evidência adicional: build PowerPC exit 0; Dolphin expanded e retail registraram `DSP_ADPCM_OK`, `AUDIO_PCM_COMPLETE` e `INPUT_OK`. A verificação adicional de histórico passou em expanded.
  - `tools/test_dolphin_m5.ps1 -Profile expanded|retail` executado para ambos os perfis com exit 0. Logs em `build/wii/m5-adpcm-expanded.log` e `m5-adpcm-retail.log`.
  - Evidência: `make -B -f Makefile.wii` → exit 0. Dolphin `retail` e `expanded`, 8 s → `[M5] INPUT_OK`, `[M5] AUDIO_PCM_COMPLETE`, `[M0] FRAMES_10_OK`. Logs em `build/wii/m5-retail.log` e `build/wii/m5-expanded.log`.
  - Pendente: validar troca e desconexão de controles reais ou emulados, playback sustentado e suporte a DSP-ADPCM. O teste de bordas usa amostras sintéticas. Handoff em `docs/handoffs/2026-12-30-m5-backends.md`.

- `[~]` **M6 — Primeiro Boot Jogável Completo no Dolphin (Memória Expandida)** (`@codex`, branch `main`, 2026-12-30)
  - Escopo: integrar M1–M5, stubbar SpeedTree dinâmico e vídeos Bink (skip/THP), estabilizar Havok 7.1.0 sem SSE.
  - Critério de DONE: entrar no menu, carregar save/novo jogo (interior de Goodsprings) e caminhar/interagir no Dolphin.
  - Codex integrou descoberta de referências estáticas, montagem de cena e câmera livre controlada por input. A fixture sintética de duas referências passou `STATIC_REFERENCE_FIXTURE_OK` e `CAMERA_OK` em `build/wii/world-cell-gx.log`. Menu, carregamento de jogo, colisão, gameplay e validação com dados reais continuam pendentes.

---

## Macro-Fase B — "Make It Fit & Fast" (Hardware Real da Wii)

- `[ ]` **M7 — Conversor Offline de Assets (PC → HDD USB 2.0)**
  - Escopo: ferramenta Python/C++ sobre `Data/` do jogador: remover normal/bump/glow maps, priorizar/simplificar LODs (`_lod.nif`), `.dds` → `.tpl` (CMPR), áudio → DSP-ADPCM, remover zlib dos `.bsa` e gravar big-endian alinhado a 32 bytes.
  - Critério de DONE: pipeline converte um subconjunto real de assets e carrega no Dolphin/Wii sem erros de alinhamento/endianness.

- `[ ]` **M8 — Streaming Assíncrono USB 2.0 + Orçamento de 24 MB MEM1 / ~54 MB MEM2**
  - Escopo: janela deslizante de células, overlays de código frio em MEM2, pool agressivo de descarte e auto-tuner de fade distance/LOD para **33,3 ms/frame (30 fps)** e **< 54 MB de MEM2** sem memory override.
  - Critério de DONE: execução estável em Dolphin (24/64 MB) e revalidação em Wii real com HDD USB 2.0 + IOS58.
  - Continuação M1: FaceGen probe 7/13 após declarar cedo especializações `FaceGenMatrix<float>` e remover uma exceção impossível de overflow em alocação de `char` para compatibilidade com `-fno-exceptions`. As seis falhas restantes incluem overlays não triviais e construções no manager; não concluído.
  - FaceGen probe avançou para 8/13: `BSFaceGenModelExtraData` mantém `NiPointer` como campo direto no offset original; alias inteiro sem usos removido. Ainda há cinco unidades falhando, incluindo overlay de `BSFaceGenAnimationData`, construtores de manager e caminhos de FaceGenMatrix.
  - FaceGen probe: 9/13. `bsfacegenmodel_ob1_variant.cpp` agora preserva `Object_Length_error_Thunk` como fatal via `abort()` em GEKKO, compatível com `-fno-exceptions`; size-file declarations no `bsfacegenmodel.cpp` usam `uint64_t`. Restam as units com overlays de `BSFaceGenAnimationData`, FaceGen model variant e outros erros de ABI/construção.
  - FaceGen probe avançou de 9/13 para 12/13: `BSFaceGenAnimationData` usa campos runtime diretos sob GEKKO e acessores de byte para flags nos offsets 0x189/0x18b/0x18e; três unidades que dependiam do overlay passaram. Resta `bsfacegenanimationdata_h_unit.cpp`, com mismatch de enum nas declarações geradas de BS_FACEGEN_EXPRESSION/PHONEME e um uso de flag no header.
  - FaceGen probe concluído: `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/fallout_shared/facegen` → 13/13, exit 0. Corrigidos enums com underlying `int`, acessores GEKKO para flags do overlay `BSFaceGenAnimationData` e chamadas de getters/setters. Isso cobre o módulo FaceGen isoladamente; M1 ainda precisa compilar demais módulos core, linkar o motor e validar runtime.
  - Probes dos outros módulos M1 reexecutados: `bscore` 36/36; `bssystem` 19/23; `bssystemutilities` 12/13; `bsmain` 7/10; `nisystem` 21/25. Foram incluídas definições/forward declarations de `PTYPE` e notification enum; esses dois resultados não mudaram a contagem dos módulos. Falhas restantes de sistema incluem APIs Win32, agregados não triviais, especialização após instanciação, headers CRT/variadic e `__try/__except`. M1 não pode ser marcada DONE ainda.
  - `bssystem` avançou 19/23 → 20/23: `archive.cpp` passou da incompatibilidade `__if_not_exists` e operadores de alocação agora usam `g_memoryManager` em GEKKO. Restam três unidades com I/O Win32/filefinder.
