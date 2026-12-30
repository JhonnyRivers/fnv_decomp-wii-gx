# Handoff — Onda 1 Multi-LLM (`M1`, `M2`, `M3` WIP)

- **Data:** 2026-12-29
- **Coordenador:** Gemini Helium (não escreveu código de implementação; apenas orquestrou LLMs gratuitas, auditou compilação/símbolos e salvou branches)
- **Status:** `[!]` pausado por limites de taxa/cota nas LLMs gratuitas externas (`OpenCode` + `Free LLM API`)

## 1. Concluído nas Branches (Verificado com `devkitPPC` GCC 16.2.0)

- **`feat/m1-msvc-endian`** (`.worktrees/m1-msvc-endian`):
  - `docs/adr/ADR-0003-endianness-byteswap-strategy.md` (4659 B) — gerado por `freellmapi/free-router`
  - `platform/wii/compat/msvc_compat.h` (2665 B) — gerado por `opencode/big-pickle`
  - `platform/wii/compat/endian_wii.h` (3910 B) — gerado por `opencode/muse-ember-1.1-free`
  - `platform/wii/compat/x86_intrinsics_compat.h` (1387 B) — gerado por `opencode/flint-v1.1-free`
  - `platform/wii/compat/test_compat.cpp` (4356 B, `rc=0` sem warnings) — gerado por `opencode/hy4-flash-free` *(nota: renomear `main`→`fnv_wii_m1_compat_selftest` antes de integrar)*
- **`feat/m2-pal-base`** (`.worktrees/m2-pal-base`):
  - `docs/adr/ADR-0004-pal-memory-and-fs.md` (6356 B) — gerado por `opencode/nemotron-3.5-super-vl-free`
  - `platform/wii/pal/pal_os.h` (2200 B) — gerado por `opencode/big-pickle`
  - `platform/wii/pal/pal_os.c` (3380 B, `rc=0`, 15 símbolos `pal_*` confirmados por `nm`) — reparado por `opencode/muse-ember-1.1-free`
  - `platform/wii/pal/pal_memory.h` (953 B) — gerado por `opencode/flint-v1.1-free`
  - `platform/wii/pal/pal_fs.h` (1647 B) — gerado por `opencode/mimo-v2.6-flash-free`
- **`feat/m3-pal-math`** (`.worktrees/m3-pal-math`):
  - `platform/wii/pal/pal_math.h` (6235 B, `rc=0`) — gerado por `opencode/big-pickle`

*(Dois arquivos stub de 850 B sem símbolos em M2 — `pal_fs.c` e `test_pal_base.c` — foram descartados antes do commit.)*

## 2. Bloqueio Exato

- **OpenCode Free (`opencode/*`):** retornando `FreeUsageLimitError` (`status: 429`, `retryAfterMs: 4169000` ≈ **69 min**).
- **Free LLM API (`http://127.0.0.1:31415/v1`):** `0/52` modelos responderam no scan ao vivo (`429 Too Many Requests` / `502 Bad Gateway` / timeout).

## 3. Próximo Passo Concreto

1. Aguardar ~69 min (reset da cota OpenCode) ou adicionar outro provedor em OpenCode / Free LLM API, **OU** autorizar subagentes `flash` / `flash_lite` para completar os 7 arquivos restantes:
   - M1: renomear `main`→`fnv_wii_m1_compat_selftest` em `test_compat.cpp` + integrar teste.
   - M2: gerar `pal_memory.c`, `pal_fs.c` e `test_pal_base.c` (com verificação de símbolos via `powerpc-eabi-nm`).
   - M3: gerar `pal_math_c.c`, `pal_math_ps.c`, `pal_math_asm.S` e `test_pal_math.c` (com checagem `objdump` de instruções Paired Singles).
2. Adicionar checagem `required_symbols` (`nm --defined-only`) ao orquestrador `llm_worker.py` para evitar stubs vazios em loops de reparo.
3. Após M1–M3 compilarem e passarem no Dolphin, fazer merge em `main` e abrir Onda 2 (**M4 GX/TEV** + **M5 Áudio/Controles**).
