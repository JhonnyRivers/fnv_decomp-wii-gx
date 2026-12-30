# ADR-0001: Estratégia de Port em Duas Macro-Fases (Dolphin First)

- **Status:** `ACCEPTED`
- **Data:** 2026-12-29

## Contexto

O repositório base `momusdigital/fnv_decomp` contém 2.989 unidades de tradução e 70.611 funções descompiladas (PC 1.4.0.525, x86 little-endian, MSVC 2005/2008, D3D9, DirectSound, Havok 7.1.0, SpeedTree, Bink). O Nintendo Wii possui PowerPC 750CL big-endian com **24 MB de MEM1** e **~54 MB utilizáveis de MEM2** (~10 MB superiores reservados ao IOS).

Tentar forçar o motor a caber nos limites físicos de uma Wii de varejo antes de compilar e bootar gera bloqueios prematuros por OOM e impede depurar separadamente *endianness*, convenções MSVC, GX básico, áudio e input.

## Decisão

1. **Quebra deliberada do byte-matching original:** este fork não visa manter equivalência byte-a-byte em `tools/build_and_match.py`. Mantemos as referências `@fnv 0xADDR` e `build/units.json` como documentação histórica e mapa de funções.
2. **Macro-Fase A — "Make It Run" (M0–M6):**
   - Compilar e bootar no emulador **Dolphin** com **Enable Emulated Memory Size Override** (`[Core] RAMOverrideEnable = True`, `MEM1Size` / `MEM2Size` expandidos de forma análoga ao kit oficial NDEV de 128 MB).
   - Prioridade absoluta: correção funcional, boot limpo, renderização básica GX/TEV e gameplay inicial em Goodsprings.
3. **Macro-Fase B — "Make It Fit & Fast" (M7–M8):**
   - Remover overrides de memória no Dolphin (retornar a 24 MB MEM1 / 64 MB MEM2).
   - Aplicar conversor offline de assets, streaming assíncrono USB 2.0 (IOS58), overlays de código frio em MEM2, pool agressivo de descarte e *auto-tuner* de LOD/fade para 480p @ 30 fps.
   - Revalidar periodicamente em console Wii real (*timings* de frame, edge cases de GX e stalls USB).
4. **Política de assets e executáveis:** nenhum asset proprietário ou executável da Steam é versionado no repositório. O usuário fornece sua própria pasta `Data/` em HDD externo USB 2.0; o executável executado é `fnv_wii.dol`.
5. **Uso de referências externas:**
   - `bmbowdish/fnv-mac` (Apple Silicon `arm64`, macOS): **não** é PowerPC; usado apenas como inspiração arquitetural (separação motor/PAL, alocador estilo NVHR, carregamento paralelo).
   - `xi-on-anything` (FFXI na Wii): referência concreta de `devkitPPC` + `libogc` 3.x (Tuxedo), GX nativo e paginação/código frio.
   - `fnv-web-recomp`: referência de camada PAL para FNV e *auto-tuner* de fade distance.
6. **Build Wii separado:** o build nativo usa `Makefile.wii` e diretórios `build/wii/` + `platform/wii/`, sem interferir em `build/units.json` ou `tools/build_and_match.py`.

## Alternativas Consideradas

- **Otimizar RAM desde o dia 1 (Wii de varejo desde M1):** descartado por acoplar depuração de compilação/endianness/GX com erros de falta de memória.
- **Reimplementar o jogo do zero usando apenas assets:** descartado; o objetivo do fork é preservar a lógica original descompilada de `fnv_decomp`.
- **Manter `build_and_match.py` passando em todas as mudanças:** inviável para um port cross-architecture (x86 MSVC → PowerPC GCC EABI big-endian).

## Consequências

- Avanço mais rápido até o primeiro boot jogável no Dolphin.
- `build/fnv_wii.dol` da Macro-Fase A **não** rodará em Wii de varejo até a conclusão da Macro-Fase B.
- Toda tarefa de M0–M6 deve registrar telemetria de pico de RAM (`OSReport`) para alimentar o planejamento de orçamento da Macro-Fase B.
