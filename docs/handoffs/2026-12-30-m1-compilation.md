# Handoff — M1 compilação — 2026-12-30

## Concluído

- Adaptadas declarações de tipos, templates, arquivos CRT e operações atômicas para GCC PowerPC.
- `bscore` compilou 29/29 unidades em objetos individuais.
- Criada a sondagem genérica `tools/wii_probe_module.ps1`.
- Adicionados créditos de autoria das adaptações por Codex, preservando os créditos originais.

## Pendente

M1 continua bloqueada. A sondagem de objetos registrou `bssystem` 20/23, `bssystemutilities` 12/13, `bsmain` 3/10, `nimain` 152/202 e `nisystem` 19/25. Restam dependências Windows, propriedades MSVC, SSE e diferenças de templates. Não houve link do motor completo.

Logs e CSV locais estão em `build/wii/module-probe/` e `build/wii/bscore-probe/`. As alterações em headers gerados precisam ser incorporadas ao gerador antes de regenerar.

## Último build e Dolphin

- `make -B -f Makefile.wii` → exit 0 para o bootstrap.
- `tools/wii_probe_bscore.ps1` → 29/29, exit 0.
- Dolphin expanded, 8 s → exit 0, `[M1] COMPAT_OK`, `[M2] HEADER_OK`, `[M2] OS_OK`, `[M0] FRAMES_10_OK`.

## Próximo passo

Revisar os três logs restantes de `bssystem` e as dependências comuns de `nimain`. Implementar as integrações de plataforma necessárias e repetir as sondagens. A conclusão exige compilar os módulos core e Gamebryo completos.

O teste de compatibilidade também exercita incremento e decremento atômicos no Broadway. O build e o Dolphin expanded passaram após a inclusão desse teste.

## Verificação adicional

A sondagem recursiva de `src/bscore` compilou 36/36 arquivos PowerPC com exit 0. A sondagem anterior de 29 arquivos abrangia apenas a raiz do módulo. O motor completo ainda depende dos demais módulos.

## Rodada M3 e M1

- M3: implementações C de referência para Mat4, operações em lote, Vec4 e transformação Vec3. Teste integrado ao bootstrap.
- Build PowerPC exit 0. Dolphin expanded registrou `[M3] MATH_REF_OK` em `build/wii/m3-ref.log`.
- M1: adicionada compatibilidade para a indicação de otimização `__assume`. Sondagem bscore 29/29, exit 0.
- M3 ainda requer caminhos Paired Singles, assembly medido e comparação numérica no Dolphin. M1 mantém os bloqueios documentados acima.

## Paired Singles

- Codex implementou operações Vec4 e multiplicação e soma em lote com Paired Singles, incluindo cauda de tamanho ímpar.
- Build Wii exit 0; Dolphin expanded registrou MATH_REF_OK em build/wii/m3-ps.log.
- Mat4 e transformação Vec3 ainda usam a referência C. Benchmarks e assembly seguem pendentes.
