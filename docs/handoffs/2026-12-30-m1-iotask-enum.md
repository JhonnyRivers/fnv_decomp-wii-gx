# Handoff — M1 enum de prioridade I/O — 2026-12-30

Responsável `@codex`, branch `main`.

## Concluído

- `include/IOTask.h` agora inclui `IO_TASK_PRIORITY.h` e remove o forward declaration inválido `enum IO_TASK_PRIORITY;`.
- A alteração corrige as unidades de header e manager que dependem de `IOTask.h` em GCC C++.
- Corrigida a ordem de declaração da especialização `ThreadInterfaceManager<LockFreeQueue<bhkRigidBody*>::QueueDeleteManagerTag>` antes dos `sizeof` que forçam sua instanciação.

## Resultado exato da compilação

- `powershell -ExecutionPolicy Bypass -File tools/wii_probe_module.ps1 -Module src/bsmain` → exit 1 porque ainda há unidades com falha; compilou **6/10** (antes 3/10).
- Os logs ficam em `build/wii/module-probe/bsmain/`. Falhas restantes: `bsmultiboundaabb_h_unit.cpp` (intrinsics SSE), `bsstream_h_unit.cpp` (membro `NiPointer` em anonymous aggregate), `queuedfiles.cpp` e `queuedfiles_o2_variant.cpp` (Windows em `ShadowSceneLight.h`).
- Nenhum link de `bsmain` ou do motor completo foi realizado.

## Próximo passo concreto

Resolver a dependência compartilhada de Windows/D3D sem gerar declarações fictícias no link. Antes disso, auditar o layout e o ciclo de vida do `NiPointer` em `BSStream.h` para substituir o anonymous aggregate inválido com uma representação C++ padrão que preserve o layout.
