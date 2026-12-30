# Roster de Agentes Multi-LLM (`fnv_decomp-wii-gx`)

Resultados medidos ao vivo em `2026-12-29` (teste de latência e acurácia C big-endian `fnv_bswap32`):

| Modelo | Provedor | Latência | Papel Atribuído |
|---|---|---:|---|
| `opencode/big-pickle` | OpenCode Free | 7.26s | **Agente M1** — Adaptação MSVC/C++, auditoria de endianness e `ADR-0003` |
| `opencode/mimo-v2.6-flash-free` | OpenCode Free | 6.57s | **Agente M2** — `PAL_OS` (Tuxedo), `PAL_Memory` (MEM1/MEM2), `PAL_FS` (USB/IOS58) |
| `opencode/nemotron-3.5-super-vl-free` | OpenCode Free | 7.09s | **Agente M3** — `PAL_Math` (C `-O3`, Paired Singles, PPC Assembly seletivo) |
| `opencode/muse-ember-1.1-free` | OpenCode Free | 3.34s | Worker rápido / fallback de implementação e testes unitários |
| `opencode/flint-v1.1-free` | OpenCode Free | 5.03s | Worker rápido / fallback para M2/M4/M5 |
| `opencode/iceman-free` | OpenCode Free | 6.23s | Worker / fallback de refactoring e scaffold |
| `opencode/hy4-flash-free` | OpenCode Free | 10.75s | Fallback adicional |
| `freellmapi/llama-3.3-70b` | Free LLM API (`Meta-Llama-3_3-70B-Instruct`) | 1.98s | Revisor rápido / segunda opinião / geração de ADRs e docs |
| `freellmapi/mistral-small-3.2-24b` | Free LLM API (`Mistral-Small-3.2-24B-Instruct-2506`) | 2.28s | Fallback rápido C/docs |
| `freellmapi/free-router` | Free LLM API (`openrouter/free`) | 1.20s | Fallback rápido |
| `freellmapi/claude-sonnet-4-5` | Free LLM API (`qwen3-vl-30b-a3b`) | 4.79s | Fallback adicional |

## Modelos Indisponíveis / Rate-Limited no Probe (2026-12-29)
- `opencode/deepseek-v4.1-flash-free` (timeout)
- `freellmapi`: `qwen3.5-397b`, `deepseek-v4.1-flash-1017`, `gpt-oss-120b`, `gpt-oss-20b`, `qwen3.8-flash-next`, `nemotron-3.5-lightning`, `fusion` (429); `kilo-auto`, `qwen3.8-27b`, `qwen3.6-35b-a3b`, `qwen3.5-9b` (502); `nemotron-3-ultra-550b-a55b` (503); `auto`, `claude-opus-4-5`, `claude-haiku-4-5`, `gemma-4-26b-a4b` (timeout).

## Modelo Coordenador
- **Gemini Helium** — atua exclusivamente como coordenador (triagem, revisão de diffs, validação de build/Dolphin, merges, commits/pushes e intervenção pontual apenas quando agentes gratuitos travam).
