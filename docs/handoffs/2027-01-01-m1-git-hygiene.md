# Handoff — Higiene Git e Avanço M1 (`feat/m1-port-continue`)

- **Data:** 2027-01-01
- **Autor:** `@codex` / Antigravity (coordenador)
- **Branch:** `feat/m1-port-continue` (base `838e1273`, igual a `main` / `origin/main`)

## 1. Higiene Git
- Removido `.git/index.lock` obsoleto (0 bytes, timestamp `2026-12-31 19:37:44`, nenhum processo `git` ativo).
- Consolidados e verificados os shims que estavam em staging/working tree na raiz: `Makefile.wii`, `platform/wii/compat/msvc_compat.h`, `platform/wii/compat/msvc_crt_compat.h`, `platform/wii/compat/windows.h`, `tools/wii_probe_bscore.ps1`, `tools/wii_probe_module.ps1`.
- Worktrees externas preservadas sem exclusão (possuem WIP não mergeado):
  - `.worktrees/m1-nimain-wii` (`feat/m1-nimain-wii`, 4 commits + modificações locais)
  - `.worktrees/m3-pal-math` (`feat/m3-pal-math`, arquivos locais não commitados)
  - `feat/m6-real-scene` (1 commit sobre `0b514590`)

## 2. Correções M1 Aplicadas (todas isoladas sob `#ifdef GEKKO` / `#ifndef GEKKO` onde aplicável)
- `platform/wii/compat/msvc_compat.h`: adicionado `#define __pragma(x)` vazio para GCC.
- `platform/wii/compat/windows.h`: adicionados `MAX_PATH`, `WIN32_FIND_DATAA`, `FindFirstFileA`, `FindClose`, `DeleteFileA`, `CreateDirectoryA`, `FileTimeToSystemTime`, `SystemTimeToTzSpecificLocalTime`.
- `include/BSDiscBootSystemUtility.h` e `src/bssystemutilities/bsdiscbootsystemutility.cpp`: enum completo em `GEKKO`, guard em `strcpy_s` manual e `__asm` x86.
- `include/ActorPackageData.h`: `#include "PTYPE.h"` em `GEKKO`.
- `src/bssystem/filefinder.cpp`: guards `#ifndef GEKKO` nas redeclarações conflitantes de `strrchr` e `strcat_s`.
- `src/gamebryo2.2/corelibs/nimain/nimaterial.cpp` e `nitmapbase_h_unit.cpp`: `#include <windows.h>` sob `GEKKO`.
- `src/gamebryo2.2/corelibs/nimain/ninifimagereader.cpp`: `#include "../../../../include/fnv_interlocked_compat.h"` sob `GEKKO`.

## 3. Resultados dos Probes PowerPC (`devkitPPC` GCC 16.2.0)
| Módulo | Antes | Depois | Restante |
|---|---:|---:|---|
| `src/bscore` | 29/29 | **29/29** | — |
| `src/bsmain` | 10/10 | **10/10** | — |
| `src/bssystemutilities` | 12/13 | **13/13** | — |
| `src/bssystem` | 19/23 | **22/23** | `archive.cpp` |
| `src/gamebryo2.2/corelibs/nisystem` | 21/25 | **22/25** | `console/nifile_console.cpp`, `console/nisystem_h_unit.cpp`, `console/nithread_console.cpp` |
| `src/gamebryo2.2/corelibs/nimain` | 190/202 | **192/202** | 10 unidades (`nidevimageconverter`, `nifixedstring_h_unit`, `nigpuprogramcache`, `nirenderedcubemap`, `nishaderconstantmap`, `niskindata`, `niskininstance`, `nistream`, `nitlargearray_h_unit`, `nitmapbase_h_unit`) |

## 4. Próximo Passo Concreto
1. Fechar a última unidade de `bssystem` (`archive.cpp`) e as 3 de `nisystem` (`nifile_console.cpp`, `nisystem_h_unit.cpp`, `nithread_console.cpp`).
2. Resolver os 10 restantes de `nimain` (incluindo `nitmapbase_h_unit.cpp`, que já teve `windows.h` incluído mas precisa checar por que ainda falhou, e `nirenderedcubemap.cpp` que inclui `d3d9.h`).
3. Avaliar cherry-pick/merge do que for único em `feat/m1-nimain-wii` e avançar para o link integrado do motor.
