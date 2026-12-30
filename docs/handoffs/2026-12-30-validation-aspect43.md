# Handoff — validação 4:3 Dolphin (2026-12-30)

## Concluído
- Revi o estado de M4 em `PROGRESS.md`: testes automatizados de GX sintético e mundo passam, mas a geometria real do jogo e captura visual seguem pendentes.
- Tentei configurar um perfil Dolphin isolado para conferir `CONF_GetAspectRatio()` em 4:3.

## Pendente / bloqueado
- `[Sysconf] AspectRatio=0` inserido em `build/wii/dolphin-aspect43-check/Config/Dolphin.ini` não teve efeito: o DOL ainda reportou `aspect=16:9`.
- A interface Dolphin abriu no perfil isolado, mas a automação não conseguiu selecionar a aba Wii (erro: `element 48 is not available in cached app state`). Nenhuma alteração no SYSCONF foi confirmada.
- Não marcar M4 como DONE. Repetir o teste com perfil Wii/SYSCONF configurado pelo próprio Dolphin e confirmar pelo `OSReport`; depois validar proporção de geometria e captura.

## Resultado exato do último teste
- `tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 2 -UserDir build/wii/dolphin-aspect43-check -LogOut build/wii/aspect43-initial.log` inicializou o perfil, mas o limite de 2 s encerrou antes de haver OSReport útil.
- A tentativa posterior com `AspectRatio=0` no INI iniciou o DOL, porém reportou `aspect=16:9`; portanto, a configuração não serviu como prova de 4:3.
- Não houve build nem modificação de código nesta sessão.

## Próximo passo concreto
- No perfil isolado, definir 4:3 pela configuração Wii do Dolphin, então executar o DOL e conferir `OSReport` + captura; manter M4 `[~]` até geometria real e captura comprovadas.
