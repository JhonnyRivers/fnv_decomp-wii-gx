# AGENTS.md — Contrato Multi-LLM (`fnv_decomp-wii-gx`)

Fork nativo de `momusdigital/fnv_decomp` (Fallout: New Vegas PC 1.4.0.525, código original descompilado) para **Nintendo Wii** (PowerPC Broadway 750CL / GX / IOS58).

> Este documento é enxuto por design. Antes de editar qualquer código, leia os links abaixo conforme o módulo em que for atuar.

## 1. Documentos Obrigatórios

- **Status e donos de módulos:** [PROGRESS.md](PROGRESS.md)
- **Decisões arquiteturais (ADRs):**
  - [ADR-0001: Estratégia em Duas Macro-Fases (Dolphin First)](docs/adr/ADR-0001-port-strategy-dolphin-first.md)
  - [ADR-0002: Plataforma Wii, Middleware e Benchmarks Broadway](docs/adr/ADR-0002-platform-and-math-guidelines.md)
- **Últimos handoffs entre sessões:** `docs/handoffs/` (leia o mais recente antes de começar).

## 2. Regras Inegociáveis

1. **Sem assets ou executáveis proprietários:** nunca adicione `.esm`, `.esp`, `.bsa`, `.dds`, `.nif`, `.exe` ou dumps de `FalloutNV.exe` no repositório. Os jogadores fornecem sua própria pasta `Data/` via HDD USB 2.0.
2. **Não reverta ADRs `ACCEPTED` em silêncio:** para mudar uma decisão, crie um novo `ADR-XXXX`, marque o anterior como `SUPERSEDED BY ADR-XXXX` e justifique.
3. **Preserve rastreabilidade de `fnv_decomp`:** o fork rompe propositalmente a verificação byte-a-byte (`tools/build_and_match.py`), mas mantém referências `@fnv 0xADDR` e `build/units.json`.
4. **Protocolo `PROGRESS.md`:**
   - Use apenas `[ ]` (TODO), `[~]` (IN_PROGRESS com `@agent-id` / branch / data), `[x]` (DONE) e `[!]` (BLOCKED com erro/log).
   - **Nunca** marque `[x]` sem evidência real (comando executado, saída de `OSReport`, log/captura do Dolphin ou hash de commit).
5. **Handoff obrigatório:** ao encerrar toda sessão, crie/atualize `docs/handoffs/<data>-<modulo>.md` com: concluído, pendente/quebrado, resultado exato do último build/Dolphin e próximo passo concreto.
6. **Paralelismo seguro:** cada módulo ativo deve ter dono único em `PROGRESS.md` e usar branch / `git worktree` dedicada (ex.: `feat/m2-pal-math`, `feat/m4-gx-renderer`), alterando apenas os diretórios do seu contrato.
7. **Foco em Macro-Fase A:** não otimize prematuramente para caber nos 24 MB MEM1 / ~54 MB MEM2 antes do jogo compilar, bootar e rodar no Dolphin com memória expandida.

## 3. Build e Validação (M0)

```bash
# Build do executável Wii (separado de tools/build_and_match.py)
make -f Makefile.wii

# Execução headless / automatizada no Dolphin (Linux/macOS/MSYS2/Git Bash)
bash tools/run_dolphin.sh --profile expanded --timeout 8
bash tools/run_dolphin.sh --profile retail --timeout 8

# Windows PowerShell nativo
powershell -ExecutionPolicy Bypass -File tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 8

# Depuração GDB Stub (1 cliente por boot; desconectar encerra a sessão)
bash tools/run_dolphin.sh --profile retail --gdb 2159 &
python tools/gdb_verify.py --elf build/fnv_wii.elf --port 2159
```

- Ambiente local conhecido (Windows): `devkitPPC` em `C:\devkitPro\devkitPPC` (GCC 16.2.0), `libogc` 3.2.1 (Tuxedo) em `C:\devkitPro\libogc`, Dolphin 2612 em `E:\Projetos-Vibe-Code\Wii\Dolphin-x64\Dolphin.exe`.
- O script de teste usa user-dir isolado (`build/wii/dolphin-user/`) e **não** altera o perfil real do usuário.
- Em Windows, `c:\devkitPro\msys2\usr\bin\git.exe` pode conflitar em sandboxes; prefira `C:\Program Files\Git\cmd\git.exe` se ocorrer erro MSYS2.

## 4. Diretrizes de Código e Diretórios do Port

- Código específico da Wii fica isolado em `platform/wii/` (ex.: `boot/`, `pal/`, `gx/`, `audio/`, `input/`).
- **C** para baixo nível (GX, USB, áudio, arenas de memória).
- **C++** (`-fno-exceptions`) para motor, gameplay, IA, cena e integração com `fnv_decomp`.
- **Paired Singles** em `PAL_Math` para matrizes 4×4 (2.29x), FP em lote (1.64x) e Vec4 FMA (1.21x).
- **Assembly PPC** apenas onde medido (ex.: transformações 3D em lote, 1.15x). Vetores 3D simples ficam em C `-O3`.

## Créditos de autoria

Ao alterar código, registre @codex ou Codex como autor das adaptações feitas pelo agente. Preserve os créditos e as referências de autoria existentes.
