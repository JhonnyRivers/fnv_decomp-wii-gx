# Auditoria geral e validação USB

Responsável: `@codex`, validação e atualização de documentação/harness, 2026-12-30.

## Estado observado

- M1 segue bloqueada para integração completa. Probes atuais: `bscore` 29/29; `bsmain` 7/10; `nimain` 177/202; `nisystem` 19/25; `bssystem` 20/23; `bssystemutilities` 12/13. São compilações de unidades isoladas, sem link do motor.
- M2 tem `pal_memory.c`, `pal_fs.c`, parser de registros e BSA implementados. Self-tests e fixtures de parser usam devoptab sintético e/ou SD virtual; USB mass storage real e IOS58 não foram testados.
- M3 executa self-test de referência/Paired Singles e benchmark em Dolphin. Resultado observado: `MAT4_BENCH iterations=8192 ref_us=6762 ps_us=5610` (~1,21× nesse benchmark), sem validade como medição Broadway. Não existe `pal_math_asm.S`; a função de transformação Assembly delega à C.
- M4, com o DOL observado em `build/fnv_wii.dol` (timestamp 09:57:14, inalterado durante os testes), passou `test_dolphin_world.ps1` e `test_dolphin_gx.ps1` em expanded e retail. A cena é sintética e usa SD virtual. Não há geometria real, captura validada ou teste 4:3.
- M5 passou `test_dolphin_m5.ps1` em expanded e retail no mesmo DOL: `INPUT_OK`, `DSP_ADPCM_OK`, `AUDIO_PCM_COMPLETE` e `FRAMES_10_OK`. Input e som são sintéticos; hot-plug e playback sustentado seguem pendentes.
- M6 ainda não entrou no menu, carregou Goodsprings ou executou gameplay. Não há pacote `apps/<app>/boot.dol` + `meta.xml` validado pelo HBC.
- M7 e M8 continuam TODO.

## Dolphin e USB

- A página do [Homebrew Channel no Dolphin Wiki](https://wiki.dolphin-emu.org/index.php?title=Homebrew_Channel) diz que o Dolphin não encaminha USB storage ao HBC, nem por passthrough nem emulado. A página lista revisões até Dolphin 2612.
- O [IOS.cpp atual do Dolphin](https://github.com/dolphin-emu/dolphin/blob/master/Source/Core/Core/IOS/IOS.cpp#L3143-L3158) ainda marca `/dev/usb/usb`, `/dev/usb/msc`, `/dev/usb/hub` e `/dev/usb/ehc` como pendentes.
- `pal_fs_init(NULL)` usa `fatMountSimple("usb", &__io_usbstorage)`; o modo `DEV_SD=1` usa `fatMountSimple("sd", &__io_wiisd)`. Assim, Dolphin valida parsing e renderização por SD, mas não IOS58/MSC/USB throughput.
- O [WiiBrew IOS58](https://wiibrew.org/wiki/IOS58) registra suporte a USB 2.0 e que o HBC 1.0.8 foi a primeira versão compatível. HBC 1.1.0+ recarrega IOS; a documentação recomenda `ahb_access` quando a aplicação precisa preservar AHBPROT. O plano manda verificar `IOS_GetVersion()` dentro do app, sem inferir o IOS apenas pela origem do launch.
- Criados `docs/platform/wii-usb-storage-validation.md` e regras em `AGENTS.md` para separar fixture SD, launch do HBC e mount/read USB real. `PROGRESS.md` agora explicita que HBC listar o executável não prova leitura dos dados do jogo.

## Harness Dolphin

- `tools/run_dolphin.ps1` e `tools/run_dolphin.sh` gravam `[Analytics] Enabled = False` e `PermissionAsked = True` em perfis isolados, escolhendo não enviar estatísticas/relatórios.
- `tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 4 -UserDir build/wii/dolphin-no-analytics-check` → exit 0; o `Dolphin.ini` do perfil novo contém os dois valores. O Dolphin source declara ambos como chaves de configuração. O teste executou em batch; a confirmação visual de popup em GUI não foi feita.
- Tentei validar a sintaxe do runner shell com `C:\Program Files\Git\bin\bash.exe -n tools/run_dolphin.sh`; o Bash falhou antes de executar com `NtCreateDirectoryObject(...): 0xC0000022`.

## Build e próximo passo

- A última tentativa controlada de `make -B -f Makefile.wii` falhou antes de iniciar no MSYS2 com `NtCreateDirectoryObject(...): 0xC0000022`. O DOL apareceu atualizado depois no worktree compartilhado; os testes acima ficaram no timestamp 09:57:14, mas o comando e as flags que produziram esse arquivo não foram capturados nesta validação.
- Próximo passo: gerar um build identificável para HBC, testar em Wii real com IOS58 e um HDD FAT32: confirmar IOS, mount, hash/tamanho de arquivo, streaming sustentado, tempos de frame e erro de remoção/remontagem. Só esse ensaio valida o requisito USB de M2/M7/M8.

## Revalidação posterior: dados reais e cena NIF

- Comando: `tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 14 -DevSd -SdImage build/wii/realdata-user-fat16.img -UserDir build/wii/dolphin-realdata-explicit -LogOut build/wii/realdata-explicit.log`.
- Resultado: Dolphin encontrou dados do jogo (`[M2] GAME_DATA_RECORD_OK`), mas falhou ao ler o root NIF: `[M6] NIF_CHILD_COUNT_INVALID block=0 type=BSFadeNode children=4294967295 left=16`, depois `STATIC_REFERENCE_LOAD_FAILED` e `GX_EFB_PIXELS_FAILED center=0,0,0 corner=0,0,0`. A cena real não renderizou. Isso usa imagem SD virtual e não testa USB.
- A lista de objetos NIF do NifTools identifica `BSFadeNode`; o [schema nif.xml público](https://github.com/ColeDeanShepherd/TESUnity/blob/master/nif.xml) o define como derivado de `NiNode` sem campos extras nessa subclasse. Isso torna a posição de leitura/cursor um ponto de investigação, mas não determina a causa do valor inválido. Comparar layout e offsets do bloco do arquivo de teste fornecido pelo usuário antes de atribuir defeito ao parser.
- `make -B -f Makefile.wii` continua bloqueado antes de iniciar: MSYS2 `NtCreateDirectoryObject(...): 0xC0000022`. Os logs de Dolphin usaram o DOL existente, não um build reproduzido nesta rodada.
- Referência de formato: [NIF Object List (NifTools)](https://www.niftools.org/nifxml/niobject_list.html).

## Revalidação sintética posterior

- `powershell -ExecutionPolicy Bypass -File tools/test_dolphin_world.ps1 -Profile expanded` → exit 0, `World GX validation passed (expanded)`.
- `powershell -ExecutionPolicy Bypass -File tools/test_dolphin_world.ps1 -Profile retail` → exit 0, `World GX validation passed (retail)`.
- Ambos os logs registram `DEV_SD_FIXTURE_OK`, `BSA_FIXTURE_OK`, `NIF_INDEX_FIXTURE_OK`, `STATIC_REFERENCE_FIXTURE_OK`, `CAMERA_OK`, `GX_EFB_PIXELS_OK center=0,38,0 corner=18,24,32` e `FRAMES_10_OK`. Também registram `GAME_DATA_UNAVAILABLE`: a fixture não carrega os dados reais. Isso confirma a regressão como específica do caminho de NIF/dados reais observada acima, mas não isola sua causa.
- Após os testes: `build/fnv_wii.dol`, 558720 bytes, SHA-256 `DDD46F65C989CBE583E18D41A7F394ECCE3D02C3D6E64392C9537E33BC0BDF7D`, timestamp 2026-12-30 10:39:54. Os scripts de teste não compilam; este hash identifica o artefato observado, sem registrar sua proveniência de build.
- Build repetido nesta rodada: `make -B -f Makefile.wii DEV_SD=1` → exit 1 antes de iniciar, erro MSYS2 `NtCreateDirectoryObject(...): 0xC0000022`.
- Próximo passo de validação: conseguir build reproduzível, manter/hash do artefato antes e depois dos testes, então investigar o bloco root NIF usando offsets verificáveis. USB segue exigindo Wii real com HBC/IOS58.
- Smoke M5 no mesmo DOL existente: `tools/test_dolphin_m5.ps1 -Profile expanded` e `-Profile retail` → exit 0 nos dois, com `INPUT_OK`, `DSP_ADPCM_OK`, `AUDIO_PCM_COMPLETE` e `FRAMES_10_OK`; logs `build/wii/m5-adpcm-expanded.log` e `m5-adpcm-retail.log`. Input e tom seguem sintéticos, sem hot-plug nem playback sustentado.
- Revalidação atual com imagem de dados: `tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 14 -DevSd -SdImage build/wii/realdata-user-fat16.img -UserDir build/wii/dolphin-realdata-current -LogOut build/wii/realdata-current.log` → `GAME_DATA_RECORD_OK`; depois `WORLD_FIRST_NIF_FAIL index=0 scene=-1 path=meshes/Marker_Audio.NIF`, `WORLD_MESHES_NOT_FOUND refs=118 attempts=118 first=Marker_Audio.NIF`, `STATIC_REFERENCE_LOAD_FAILED` e `GX_EFB_PIXELS_FAILED`. Não apareceu o marcador antigo `NIF_CHILD_COUNT_INVALID`; o erro atual ocorre no caminho do primeiro NIF consumido, mas não há evidência suficiente para atribuir a causa. Isso segue sendo Dolphin + SD virtual, não USB.
- Auditoria de pacote: a busca `rg --files | rg '(^|/)meta\.xml$|(^|/)apps/|boot\.dol$'` não encontrou pacote HBC, e `rg -n IOS_GetVersion platform tools` não encontrou chamada no código/scripts auditados. HBC launch e IOS58 observado pelo aplicativo continuam não verificados.
- Ambiente de build: procurei `make.exe` em `C:\Program Files\Git` e `C:\devkitPro`; só existe o make do MSYS2 (`C:\devkitPro\msys2\usr\bin\make.exe`), que repete o erro `NtCreateDirectoryObject(...): 0xC0000022`. Não encontrei alternativa instalada para reproduzir o build.
