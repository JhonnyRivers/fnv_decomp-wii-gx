# GX — Validação de pixels no Dolphin

Responsável `@codex`, branch `main`, 2026-12-30.

## Concluído

- A leitura EFB retornava zeros no perfil padrão do Dolphin. O teste de cena agora configura acesso EFB, cópias para RAM e cópias imediatas em um perfil isolado.
- `tools/test_dolphin_world.ps1` verifica carregamento sintético, câmera, pixels e frames. O teste passou em expanded e retail com `GX_EFB_PIXELS_OK center=0,38,0 corner=18,24,32` e `FRAMES_10_OK`.
- Logs locais em `build/wii/world-test-expanded.log` e `build/wii/world-test-retail.log`.

## Pendente

- A rotina de desenho de múltiplas instâncias usa `O0` após paradas observadas com otimização. A causa exata continua aberta.
- A validação visual usa geometria e texturas sintéticas. Dados reais do jogo e desempenho permanecem pendentes.

## Próximo passo

Isolar a parada no desenho otimizado e repetir o teste de pixels após qualquer alteração na rotina.
