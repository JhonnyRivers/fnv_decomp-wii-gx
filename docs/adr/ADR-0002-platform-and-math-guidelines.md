# ADR-0002: Toolchain Wii, Middleware e Diretrizes de Matemática Broadway

- **Status:** `ACCEPTED`
- **Data:** 2026-12-29

## Contexto

Precisamos padronizar o toolchain, as escolhas de middleware/armazenamento, o modelo gráfico/áudio e as regras de otimização de CPU para garantir consistência entre múltiplas sessões e LLMs.

## Decisão

### 1. Toolchain e Runtime
- **CPU alvo:** IBM Broadway (PowerPC 750CL), 729 MHz, 32-bit, **big-endian**, 256 KB L2, **Paired Singles** (sem SSE/MMX).
- **Compilador:** `devkitPPC` (`powerpc-eabi-gcc` / `g++` 16.2.0, flags `-DGEKKO -mrvl -mcpu=750 -meabi -mhard-float`).
- **Bibliotecas:** `libogc` 3.2.1 com **Tuxedo** para threads/sincronização (evitando o overhead de ~1 MB do antigo LWP).
- **Sistema de arquivos / I/O:** `libfat`/`libdvm` sobre **HDD externo USB 2.0 via IOS58** (~30 MB/s reais típicos em Wii, superior ao DVD 6x e mais rápido/confiável que o leitor SD interno). Documentar requisito de IOS58 e alimentação externa/cabo Y.

### 2. Vídeo, Gráficos e Áudio
- **GPU:** Hollywood (GX) — pipeline fixo com 16 estágios TEV, 1 MB de memória de texturas, 3 MB eDRAM (EFB).
- **Sem shaders HLSL / bump mapping:** remover/desimplementar shaders programáveis, `_n.dds`, `_g.dds` e cubemaps. Usar TEV fixo (1–4 estágios: textura difusa + iluminação por vértice `GX_SetChanCtrl` + névoa atmosférica).
- **Saída de vídeo:** 480p progressivo, suporte nativo a **4:3** e **16:9 widescreen anamórfico** (`VIDEO_GetPreferredMode(NULL)` + `CONF_GetAspectRatio()`, ajustando `viWidth`/`viXOrigin`, projeção e HUD ortográfico).
- **Áudio:** DSP Macronix (121,5 MHz) via `aesndlib` (até 32 vozes) em formato **DSP-ADPCM** (4 bits/amostra, blocos de 8 bytes).

### 3. Regras de Linguagem e Benchmarks Reais na Wii

Referência medida em **hardware real de Nintendo Wii** (`1.00x = C -O2`):

| Workload | Melhor implementação medida | Desempenho relativo |
|---|---|---:|
| Integer arithmetic | Assembly | 1.04x |
| Floating-point arithmetic | Paired Singles | 1.64x |
| 3D vector operations | C `-O3` | 1.00x |
| 4x4 matrix multiplication | Paired Singles | 2.29x |
| 3D coordinate transformations | Assembly | 1.15x |
| Vec4 FMA | Paired Singles | 1.21x |

**Regras obrigatórias:**
1. **C** para infraestrutura de baixo nível (GX, USB, áudio, memória, arenas).
2. **C++** com `-fno-exceptions` para motor, gameplay, entidades, IA, animação e grafo de cena.
3. **Paired Singles** em `PAL_Math` para multiplicação de matrizes 4×4 (2.29x), aritmética FP em lote (1.64x) e Vec4 FMA (1.21x), sempre com testes de equivalência numérica.
4. **PowerPC Assembly** apenas seletivamente onde medido (ex.: loops quentes de transformação de coordenadas 3D, 1.15x). Não assumir que Assembly manual supera GCC `-O2/-O3`.
5. **Operações vetoriais 3D simples** ficam em **C `-O3` (1.00x)**.

## Alternativas Consideradas

- **Manter LWP legado:** descartado; Tuxedo reduz footprint de RAM e oferece base moderna na `libogc` 3.x.
- **Emular shaders HLSL em software / multi-pass pesado:** descartado; inviável para 30 fps no GX de 1 MB de TMEM.
- **Carregar assets via DVD ou cartão SD interno:** descartado como alvo principal por largura de banda/confiabilidade inferiores ao HDD USB 2.0 com IOS58.
- **Assembly manual generalizado:** descartado com base nos benchmarks reais acima.

## Consequências

- A camada `PAL_Math` (M3) nasce com suíte de equivalência numérica e microbenchmarks no Dolphin/Wii.
- O conversor offline (M7) é parte integrante da arquitetura para entregar TPL/CMPR e DSP-ADPCM alinhados a 32 bytes em big-endian.
- O código de `fnv_decomp` deve compilar com `-fno-exceptions` (exigindo revisão de eventuais `try/catch`/EH em M1).
