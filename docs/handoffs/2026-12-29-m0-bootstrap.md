# Handoff — M0 Bootstrap (`fnv_decomp-wii-gx`)

- **Data:** 2026-12-29
- **Agente:** `@gemini-helium-m0`
- **Branch:** `main` (ainda sem commit — mudanças no working tree para revisão)
- **Módulo:** M0 — Infraestrutura, Docs e Harness de Teste (`[x]` DONE)

## 1. O Que Foi Concluído

- **Documentação Multi-LLM:**
  - `AGENTS.md` — contrato universal enxuto (progressive disclosure, comandos de build/Dolphin/GDB, regras).
  - `PROGRESS.md` — painel M0–M8 atualizado com M0 marcado `[x]` e evidências reais.
  - `docs/adr/ADR-0001-port-strategy-dolphin-first.md` — estratégia em 2 macro-fases (Dolphin expanded memory primeiro, hardware real na Macro-Fase B).
  - `docs/adr/ADR-0002-platform-and-math-guidelines.md` — toolchain (`devkitPPC` 16.2.0 / `libogc` 3.2.1 Tuxedo), USB 2.0/IOS58, remoção de shaders HLSL/bump maps, áudio `aesndlib` DSP-ADPCM e benchmarks reais Paired Singles/C/ASM.
- **Build Wii isolado (sem tocar `build/units.json` ou `tools/build_and_match.py`):**
  - `Makefile.wii` — compila `build/fnv_wii.elf`, `build/fnv_wii.dol` e `build/fnv_wii.map` (intermediários em `build/wii/obj/`).
  - `.gitignore` — atualizado para ignorar `build/wii/`, `build/*.dol`, `build/*.elf`, `build/*.map`, `build/*.d`, `build/*.o` e `.worktrees/`.
- **Executável M0 mínimo:**
  - `platform/wii/boot/main_wii.cpp` — inicializa vídeo (4:3 / 16:9 via `CONF_GetAspectRatio()`), console, `WPAD`/`PAD`, imprime `BOOT_OK`, `FRAMES_10_OK`, versão `libogc`, arenas `MEM1`/`MEM2` e status `Tuxedo KThread` via `SYS_Report` (OSReport) e console. Inclui `fnv_wii_m0_heartbeat` (`noinline`) para validação de símbolos no GDB.
- **Harness Dolphin e GDB:**
  - `tools/run_dolphin.sh` e `tools/run_dolphin.ps1` — user-dir isolado (`build/wii/dolphin-user/`), perfis `retail` (24/64 MB) e `expanded` (64/128 MB via `RAMOverrideEnable = True`), áudio desligado por padrão, captura de `OSREPORT` / `OSREPORT_HLE` em arquivo.
  - `tools/gdb_verify.py` — cliente RSP de conexão única compatível com Dolphin 2612 (suporta `p40`/`p43` quando `g` retorna apenas 128 bytes GPR0..31) e resolução de `PC`/`LR` via `powerpc-eabi-nm` + `powerpc-eabi-addr2line`.

## 2. Resultado Exato do Último Build e Execução no Dolphin

- **Toolchain detectado:**
  - `devkitPPC` GCC `16.2.0` (`C:\devkitPro\devkitPPC\bin\powerpc-eabi-gcc.exe`)
  - `libOGC` Release `'v3.2.1'` (com Tuxedo em `C:\devkitPro\libogc\include\tuxedo\`)
  - `Dolphin 2612` (`E:\Projetos-Vibe-Code\Wii\Dolphin-x64\Dolphin.exe`)
- **Build:**
  - `make -f Makefile.wii` → `exit 0`, zero warnings (`build/fnv_wii.dol` gerado).
- **Dolphin (`expanded`):**
  - `BOOT_OK`, `FRAMES_10_OK`
  - `MEM1 Arena: 65441792 bytes (62.41 MiB) [0x80197000 - 0x84000000]`
  - `MEM2 Arena: 133869440 bytes (127.67 MiB) [0x90000800 - 0x97fab780]`
  - `Video: 640x480 (viWidth=678, viXOrigin=21) aspect=16:9 progressive=no`
  - `Tuxedo KThread: 0x800ce5c8 prio=0x3f OK`
- **Dolphin (`retail`):**
  - `BOOT_OK`, `FRAMES_10_OK`
  - `MEM1 Arena: 23498752 bytes (22.41 MiB) [0x80197000 - 0x81800000]`
  - `MEM2 Arena: 56405888 bytes (53.79 MiB) [0x90000800 - 0x935cb780]`
- **GDB Stub (Dolphin 2612):**
  - `tools/gdb_verify.py --elf build/fnv_wii.elf --port 2159` → `exit 0` (`GDB_VERIFY_OK`)
  - Initial stop: `PC=0x80003f00 (__app_start @ tuxedo/common_crt0.S:10)`
  - Breakpoint hit: `PC=0x800045a8 (fnv_wii_m0_heartbeat @ main_wii.cpp:26)`, `LR=0x800043f0 (main @ main_wii.cpp:141)`

## 3. Notas de Ambiente / Pendências

- **Observação Windows/Sandbox:** `c:\devkitPro\msys2\usr\bin\git.exe` e `make.exe` falham em sandboxes com `0xC0000022` (`NtCreateDirectoryObject`); usar `C:\Program Files\Git\cmd\git.exe` para git.
- **Observação Dolphin 2612 GDB Stub:**
  - `GDBPort = 2159` **precisa** estar em `[General]`, não em `[Core]`.
  - O pacote `g` retorna apenas 128 bytes (GPR0..GPR31); `PC` e `LR` são lidos via `p40`/`p43`.
  - Para breakpoints de execução (`Z0`) dispararem de forma confiável no Dolphin 2612, ativamos `EnableDebugging = True`, `CPUCore = 0` (Interpreter) e flag `-d` (já incorporados nos scripts `run_dolphin.sh` e `run_dolphin.ps1` quando GDB está habilitado).
- **Pendência menor:** `tools/run_dolphin.sh` foi criado seguindo o padrão POSIX, mas neste ambiente Windows o fluxo validado foi `tools/run_dolphin.ps1`. O script `.sh` ainda deve ser revalidado sob Linux/Git Bash quando usado nesse ambiente.
- **Sem assets / jogo ainda:** `build/fnv_wii.dol` é apenas o target M0 de bootstrap.
- **Git:** alterações ainda não foram commitadas; revisar e commitar quando desejar antes de abrir worktrees paralelas.

## 4. Próximo Passo Concreto

1. **Commit inicial do M0** (opcional pelo usuário) para servir de base limpa às branches/worktrees.
2. **Iniciar Módulo M1 — Adaptação de Compilação C++ / Endianness / Convenções MSVC** (branch recomendada: `feat/m1-msvc-endian`):
   - Criar `platform/wii/compat/msvc_compat.h` neutralizando `__thiscall`, `__fastcall`, `__stdcall`, `__declspec`, `__forceinline`, `__unaligned`, etc., e fallbacks portáveis para intrinsics x86/SSE/x87.
   - Auditar os primeiros módulos core em `src/bscore/`, `src/bssystem/` e `src/gamebryo2.2/corelibs/nimain/` quanto a leitura binária direta / `reinterpret_cast`.
   - Criar `docs/adr/ADR-0003-endianness-byteswap-strategy.md` definindo a estratégia big-endian para `.esm/.bsa/.nif/.kf/.dds` e saves antes de implementar conversões.
   - Adicionar um conjunto incremental de arquivos core ao `Makefile.wii` e comprovar compilação PowerPC EABI sem erros.
3. **Em paralelo (opcional, em worktree separada):** M3 (`feat/m3-pal-math`) pode começar de forma independente porque `PAL_Math` não depende de M1 estar completo.
