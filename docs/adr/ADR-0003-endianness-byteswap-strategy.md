# ADR-0003: Estratégia de Byte-Swap de Endianness para Formatos PC Little-Endian no Wii

- **Status:** `ACCEPTED`
- **Data:** `2026-12-29`

## Contexto

O repositório base `momusdigital/fnv_decomp` é nativo de PC x86 little-endian (MSVC 2005/2008, D3D9). Todos os formatos de dados do jogo — `.esm`, `.esp`, `.bsa`, `.nif`, `.kf`, `.dds` e saves do PC — armazenam inteiros, floats e índices em little-endian. O Nintendo Wii utiliza PowerPC 750CL (Broadway) em **big-endian**, com 24 MB de MEM1 e ~54 MB utilizáveis de MEM2.

A leitura direta de campos multi-byte desses arquivos em big-endian, sem conversão, produz valores corrompidos (por exemplo, IDs de formulário, tamanhos de blocos BSA, cabeçalhos NIF e texels DDS). Além disso, o código-fonte faz uso extensivo de extensões MSVC (`__thiscall`, `__fastcall`, `__stdcall`, `__cdecl`, `__declspec`, `__forceinline`, `reinterpret_cast`) e alguns intrinsics x86 (`_mm_`, `Interlocked`), conforme auditoria abaixo. Nenhum desses construtos garante comportamento correto ao ser compilado para PowerPC GCC EABI sem adaptação de endianness e alinhamento.

## Decisão

### 1. Macro-Fase A — Helpers de runtime (`platform/wii/compat/endian_wii.h`)

Durante M0–M6, todo acesso a dados little-endian on-disk ou on-memory deve passar por helpers centralizados em `platform/wii/compat/endian_wii.h`:

- Funções inline `le16toh`, `le32toh`, `le64toh` (e espelhos `htole16/32/64`) implementadas com `__builtin_bswap16/32/64`.
- Leitura de campos de estruturas empacotadas ou potencialmente desalinhadas via `memcpy` para uma variável local nativa, seguida de byte-swap quando necessário. **Proibido** acessar diretamente com `reinterpret_cast<uint32_t*>(ptr_little_endian)`.
- Aplicação obrigatória nos parsers de `.esm`, `.esp`, `.bsa`, `.nif`, `.kf`, `.dds` e saves do PC.
- Os structs mantêm o layout original (padding/packing), mas campos inteiros são lidos/gravos exclusivamente pelos helpers de endianness.
- A correção de endianness é ortogonal à substituição das convenções de chamada MSVC pelas convenções PowerPC GCC EABI.

### 2. Macro-Fase B — Conversão offline (M7)

A partir de M7, o pipeline de build gera versões dos ativos estáticos já em **big-endian** e **alinhadas a 32 bytes**:

- `.bsa`, `.nif`, `.kf`, `.dds` e outros dados empacotados são pré-convertidos offline para representação nativa big-endian do Wii.
- No console, esses ativos são lidos diretamente como estruturas nativas, eliminando byte-swap por campo em runtime e reduzindo pressão de CPU em 480p @ 30 fps.
- Formatos fornecidos pelo usuário (`.esm`, `.esp`, saves de PC, mods) continuam sendo lidos em little-endian via helpers da Macro-Fase A.
- O alinhamento de 32 bytes aproveita a linha de cache do Broadway e evita penalidades de acesso desalinhado em GX e MEM1.

### 3. Tratamento seguro de `reinterpret_cast` e packed structs

- `reinterpret_cast` sobre ponteiros de dados little-endian seguido de acesso direto a membros inteiros é proibido.
- Structs empacotadas (`#pragma pack` / `__attribute__((packed))`) com layout fixo devem usar `memcpy` para campos individuais quando houver mistura de endianness ou desalinhamento.
- Adicionar `static_assert` de tamanho e alinhamento onde aplicável, documentando quais structs são little-endian on-disk versus big-endian on-Wii.

## Alternativas Consideradas

- **Byte-swap de toda estrutura ao carregar:** descartado por custo excessivo de CPU em runtime e complexidade de manutenção de espelhamento de structs.
- **Compilar com `-mlittle-endian` no PowerPC:** não suportado pelo hardware Broadway; exigiria emulação de software de todas as cargas e armazenamentos.
- **Depender apenas de conversão offline (sem helpers de runtime):** inviável, pois saves do PC, `.esm`/`.esp` de mods e a pasta `Data/` do usuário são little-endian e devem ser lidos no console.
- **Acesso direto via `reinterpret_cast` com swap manual por campo:** propenso a esquecimento de campos, violação de aliasing e problemas de alinhamento.

## Consequências

- Código de runtime mais seguro e portável entre Dolphin e Wii real.
- Macro-Fase A roda com dados little-endian lógicos via helpers; não exige ativos pré-convertidos.
- Macro-Fase B reduz overhead de byte-swap em ativos estáticos e melhora desempenho de renderização e física.
- É necessário auditar e corrigir os acessos inseguros encontrados: 44 `reinterpret_cast` em `src/bscore`, 104 em `src/bssystem`, 1333 em `src/gamebryo2.2/corelibs/nimain` e 123 em `include`.
- Builds M0–M6 não rodam em Wii de vare
