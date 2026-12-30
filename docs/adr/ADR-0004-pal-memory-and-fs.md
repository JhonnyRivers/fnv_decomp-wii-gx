# ADR-0004: PAL_OS, PAL_Memory e PAL_FS para Nintendo Wii

- **Status:** `ACCEPTED`
- **Data:** 2026-12-29

## Contexto

O port para Wii precisa rodar dentro dos limites de memória do console (MEM1 de 24 MB para o jogo/GX e MEM2 de ~64 MB disponível para o aplicativo), com endian big-endian (PowerPC Broadway 750CL), threads leves via `libogc` 3.2.1 com Tuxedo, e carregamento de assets de `Fallout: New Vegas` a partir de um HDD USB 2.0 (IOS58) sem os assets proprietários do jogo (o jogador fornece `Data/`).

A camada de abstração da plataforma (`PAL_*`) deve:
- Isolar o uso direto de `libogc`/`Tuxedo` do restante do motor (`fnv_decomp`).
- Fornecer alocação determinística de memória com alinhamento de 32 bytes (requisito do GX e do conversor offline M7).
- Suportar tanto o Dolphin (modo expandido de memória para desenvolvimento) quanto o Wii varejo (24 MB MEM1 / MEM2 limitado).
- Carregar assets do HDD USB com fallback para SD, com cabeçalhos LE (`TES4`/`.bsa`) lidos corretamente em big-endian.

## Decisão

### 1. PAL_OS — abstração sobre `libogc` 3.2.1 + Tuxedo

A camada `PAL_OS` encapsula primitivas de sistema:

- **Threads:** `KThread` (Tuxedo) encapsulado em `PAL_ThreadCreate/PAL_ThreadJoin/PAL_ThreadSleep`. Prioridades mapeadas para render, áudio, streaming de I/O e main thread do motor.
- **Mutex:** `KMutex` encapsulado em `PAL_MutexLock/PAL_MutexUnlock`. Usado para proteger a arena MEM1, a fila de streaming e o cache de texturas GX.
- **Relógio/tick:** `PPCGetTickCount()` (timebase do PowerPC, ~729 MHz) para `PAL_GetTickCount()` e medição de delta de frames. Não depende de `SYS_GetTicks` do LWP legado.
- **Inicialização:** `PAL_OS_Init()` chama `SYS_Init()`, inicializa Tuxedo, detecta o modo de memória (Dolphin expandido vs. varejo) e reporta via `SYS_Report()`.

Tudo é implementado em **C** (`platform/wii/pal/`), sem exceções C++, para manter o footprint baixo e compatível com `-fno-exceptions`.

### 2. PAL_Memory — alocador de arenas duplas (MEM1 + MEM2)

A memória é dividida em duas arenas físicas:

| Arena | Destino | Tamanho típico | Alinhamento |
|---|---|---|---|
| MEM1 (arena quente) | Código, GX, XFB, FIFO de comandos, framebuffers, objetos quentes do motor | 24 MB (varejo) / expandido (Dolphin) | 32 bytes |
| MEM2 (arena fria) | Assets, streaming de áudio/texturas, meshes, navecells, dados de jogo | ~64 MB (varejo) | 32 bytes |

Regras de alocação:
- `PAL_MemAlloc(arena, size)` retorna sempre memória alinhada a **32 bytes** (requisito de `GX_SetTexture`, XFB, DMA e conversor offline M7).
- Cada bloco tem um **cabeçalho no estilo NVHR** (`PAL_BlockHeader`: magic, tamanho, arena, flags de uso, alinhamento, ponteiro para próximo/bloco livre) armazenado imediatamente antes do payload retornado.
- Alocação FIFO dentro da arena MEM1 para objetos de curta vida (frame, comandos GX), com reset por frame (`PAL_ArenaReset`).
- MEM2 funciona como arena de streaming/paginagem para assets do `Data/` (carregados sob demanda pelo `PAL_FS`).
- **High-water mark:** `PAL_MemHighWaterMark()` reportado a cada frame via `SYS_Report()` (log do Dolphin/serial do Wii), permitindo detectar vazamentos e ajustar tamanhos de arena.
- **Deteção automática do Dolphin:** `PAL_MemoryInit()` consulta `SYS_CheckDolphin()` / variável de ambiente do emulador (ou tamanho reportado de MEM1) e, em modo expandido, aumenta a arena MEM1 disponível para desenvolvimento sem alterar o jogo varejo. Em varejo, respeita os 24 MB de MEM1.

Implementação em **C**, sem `malloc`/`free` da libc dentro das arenas.

### 3. PAL_FS — sistema de arquivos sobre POSIX/`libfat`

- **Backend:** `libfat` sobre POSIX (abertura/leitura/fechamento de arquivos padrão), alvo principal **HDD USB 2.0 via IOS58** montado em `usb:/Data/` com fallback para `sd:/Data/`.
- **Caminho de assets:** todos os caminhos são resolvidos contra a raiz `Data/` do dispositivo ativo. O jogador coloca sua pasta `Data/` (extraída de Fallout NV) na raiz do HDD ou SD.
- **Leituras alinhadas:** `PAL_FileRead()` executa leituras em blocos de **32 bytes** (buffer de staging alinhado), necessário para DMA/GX e para leitura de cabeçalhos LE.
- **Busca case-insensitiva:** `PAL_FS_LookupCaseInsensitive()` normaliza o caminho (minúsculas) antes de abrir, já que FAT32/NTFS do HDD podem ser case-insensitive e o engine do PC gera caminhos mistos.
- **Probe mínimo de cabeçalho LE:** ao abrir um arquivo, `PAL_FS_ProbeHeader()` lê os primeiros bytes e identifica:
  - `TES4` (ESM/ESP) — cabeçalho de plugin do Fallout, campos LE (big-endian do Wii exige byte-swap ao interpretar).
  - `BSA` (arquivo de arquivo Bethesda) — magic `BSA` + versão LE.
  O probe lê o mínimo necessário (menos de 64 bytes) em buffer alinhado a 32 bytes e retorna o tipo detectado sem carregar o arquivo inteiro.

## Alternativas Consideradas

- **Usar `malloc`/`free` da newlib diretamente:** descartado; sem controle de alinhamento 32 bytes, sem high-water mark e sem separação MEM1/MEM2, inviável para GX e streaming.
- **Manter LWP legado (`lwpthread`):** descartado; Tuxedo reduz ~1 MB de RAM e é a base moderna da `libogc` 3.x.
- **Carregar assets via DVD 6x ou SD interno como alvo principal:** descartado; largura de banda inferior (~6 MB/s DVD vs ~30 MB/s USB 2.0 com IOS58) e menor confiabilidade. SD mantido como fallback apenas.
- **Alocador único (somente MEM1 ou somente MEM2):** descartado; MEM1 é escasso (24 MB) e compartilhado com GX/XFB; assets grandes não caberiam.
- **Cabeçalhos LE lidos nativamente em big-endian:** descartado; obrigaria byte-swap manual em todo lugar. O probe centraliza a detecção e o conversor offline (M7) entrega dados já alinhados/endian-certos quando possível.

## Consequências

- `PAL_Memory` (M4) nasce com telemetria de high-water mark via `SYS_Report` e testes de estresse no Dolphin (modo expandido) e Wii varejo.
- `PAL_FS` (M5/M6) depende de `libfat` + IOS58; documentar requisito de IOS58, HDD com alimentação externa/cabo Y e pasta `Data/` do usuário.
- O conversor offline (M7) produz TPL/CMPR e DSP-ADPCM alinhados a 32 bytes, reduzindo trabalho de runtime no `PAL_FS`.
- Todo código de `PAL_*` fica em `platform/wii/pal/` em **C**; o restante do motor em **C++** com `-fno-exceptions`.
- Endianness: todos os cabeçalhos `TES4`/`BSA` lidos no Wii requerem leitura big-endian ou byte-swap explícito; documentar na camada de FS.
