# Handoff — cena e áudio — 2026-12-30

## Concluído

- Codex integrou a travessia de cenas NIF estáticas com transformações de nós, leitura de malha e envio ao GX.
- A imagem FAT16 sintética inclui um nó, uma forma e seus dados. O teste verifica a transformação herdada e a diferença de pixels no EFB.
- Codex implementou decodificação mono DSP-ADPCM para PCM e incluiu um tom sintético decodificado no teste de reprodução AESND.

## Pendente

- M5 segue em andamento. Faltam testes de conexão e troca de controles com entrada efetiva e reprodução sustentada.
- A cena suporta um subconjunto estático. Materiais, texturas, animação e integração ao mundo do jogo ainda precisam de trabalho.
- A compilação e ligação integral do motor permanecem pendentes em M1. O jogo ainda não chega ao menu nem ao mundo em M6.
- Não há dados reais do jogo disponíveis no teste. Não foram incluídos assets proprietários.

## Último build e Dolphin

- `make -B -f Makefile.wii` com devkitPPC → exit 0.
- Build com `DEV_SD=1` → exit 0. Dolphin expanded com a imagem sintética → `DEV_SD_FIXTURE_OK`, `NIF_INDEX_FIXTURE_OK`, `GX_EFB_PIXELS_OK center=88,58,108 corner=0,0,0`, `FRAMES_10_OK`. Log em `build/wii/scene-graph-gx.log`.
- Dolphin expanded e retail com o build padrão → `INPUT_OK`, `DSP_ADPCM_OK`, `AUDIO_PCM_COMPLETE`, `GX_EFB_PIXELS_OK` e `FRAMES_10_OK`. Após acrescentar o teste de histórico do preditor, expanded passou novamente. Logs em `build/wii/gx-expanded.log` e `gx-retail.log`.

## Próximo passo

Validar M5 com controles emulados conectados e desconectados durante reprodução sustentada. Em paralelo ao avanço dos módulos, retomar as unidades de compilação de M1 e preparar a ligação do motor para M6.
