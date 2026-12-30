# Handoff — validação do DOL atual (2026-12-30)

## Artefato

- `build/fnv_wii.dol`, 558976 bytes, SHA-256 `F2C24A1D0A51A79DF3D42AE2402ABB86F375812FD0F0ECECB8EEF646660B3D92`, timestamp local 10:46:09.
- O último commit observado é `0b514590`, mas o worktree tem fontes e ferramentas modificadas. O build Makefile falha antes de executar (`NtCreateDirectoryObject(...): 0xC0000022`). Logo, o hash identifica o binário testado, sem provar que ele foi gerado a partir do estado de fontes atual.

## Testes Dolphin

- `tools/test_dolphin_world.ps1 -Profile expanded` → exit 0. `world-test-expanded.log` contém fixture BSA/NIF/referência, câmera, `GX_EFB_PIXELS_OK projected=1 sample=304,253 center=0,38,0 corner=18,24,32` e `FRAMES_10_OK`.
- `tools/test_dolphin_world.ps1 -Profile retail` → exit 0, mesmos marcadores/pixels.
- `tools/test_dolphin_m5.ps1 -Profile expanded` e `-Profile retail` → exit 0 nos dois; `INPUT_OK`, `DSP_ADPCM_OK`, `AUDIO_PCM_COMPLETE`, `FRAMES_10_OK`. Input e áudio são sintéticos.
- Cena real com a imagem local em SD virtual: `tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 30 -DevSd -SdImage build/wii/realdata-user-fat16.img -UserDir build/wii/dolphin-realdata-latest-long -LogOut build/wii/realdata-latest-long.log` → `GAME_DATA_RECORD_OK`; `WORLD_SCENE_LOADED refs=118 attempts=118 meshes=240 vertices=16 indices=24 first=Marker_Audio.NIF`; `STATIC_REFERENCE_LOADED`; depois `GX_EFB_PIXELS_FAILED projected=1 sample=322,240 center=0,0,0 corner=0,0,0`. A montagem/leitura de dados e criação da cena avançaram; pixel EFB zero indica renderização real ainda falha.
- O log não contém `GX_DRAW_FAILED` e chega a `GX_FRAME_SUBMITTED`: a rotina aceitou/submeteu o draw, mas o pixel projetado continuou preto. No teste sintético o pixel projetado também é amostrado e passa (`sample=304,253 center=0,38,0 corner=18,24,32`). Próximo diagnóstico: comparar matriz/câmera, transformação de vértice, clipping/culling e amostra projetada entre a fixture e a primeira mesh real; isso é uma hipótese de investigação, não uma causa confirmada.
- Uma repetição com timeout 14 s parou logo após `GAME_DATA_RECORD_OK`, sem marcador de cena. Não considerar essa execução como confirmação de sucesso ou falha NIF.

## Estado e próximo passo

- M4: fixture sintética funcional nos dois perfis; geometria real ainda não validada como renderizada, EFB falha. M6: cena real é carregada parcialmente, mas menu/gameplay não foram alcançados. Isso não testa USB: a imagem é montada por SD virtual.
- M5: smoke sintético continua passando; controles reais/emulados e playback sustentado pendentes.
- Próximo passo de validação: obter build reproduzível e identificável; então repetir o ensaio de dados reais, inspecionar/registrar pixels por captura e validar menu. USB continua exigindo Wii real, HBC e IOS58.
