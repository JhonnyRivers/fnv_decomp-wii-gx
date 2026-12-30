# USB mass storage: limites do Dolphin e validação na Wii

## Resultado da pesquisa

Dolphin 2612 **não é um ambiente de validação para USB mass storage** deste port. A página de compatibilidade do [Homebrew Channel no Dolphin Wiki](https://wiki.dolphin-emu.org/index.php?title=Homebrew_Channel) registra que o Dolphin não encaminha dispositivos USB de armazenamento ao HBC, sejam passthrough físicos ou dispositivos emulados. O [código IOS atual do Dolphin](https://github.com/dolphin-emu/dolphin/blob/master/Source/Core/Core/IOS/IOS.cpp#L3143-L3158) também deixa `/dev/usb/usb`, `/dev/usb/msc`, `/dev/usb/hub` e `/dev/usb/ehc` como trabalho futuro.

Dolphin pode oferecer passthrough ou emulação para alguns periféricos USB, mas isso não equivale a um disco MSC visível para `libfat`. Um `.dol` aberto diretamente no Dolphin também não está passando pelo Homebrew Channel.

No Wii real, o HBC lista e inicia apps do SD/USB. Isso prova que o loader leu o app; depois do launch, `PAL_FS` ainda precisa montar `usb:` e abrir os arquivos do jogo. O fato de o HBC listar `boot.dol` não é prova do I/O de dados do jogo.

## O que os testes locais cobrem

O `PAL_FS` de produção monta `usb:` por `fatMountSimple("usb", &__io_usbstorage)` em `platform/wii/pal/pal_fs.c`. A `libfat` associa `usb` a `__io_usbstorage` no [mapa de interfaces Wii](https://github.com/devkitPro/libfat/blob/master/source/disc.c#L483-L525); esse driver de [USB storage do libogc](https://github.com/devkitPro/libogc/blob/master/libogc/usbstorage.c) usa os serviços de host USB do IOS.

O caminho `DEV_SD=1` faz `pal_fs_mount_dev_sd()` com `__io_wiisd`. Portanto:

- Dolphin com `DEV_SD=1` testa a leitura FAT, os parsers TES4/BSA/NIF, fixtures e renderização através do SD virtual.
- `pal_fs_selftest()` testa o wrapper POSIX com um devoptab sintético.
- Esses testes são úteis para lógica acima da camada de blocos, mas não provam detecção USB, enumeração MSC, montagem de `__io_usbstorage`, IOS58, vazão, hot-plug, alimentação do HDD ou compatibilidade de porta.
- O boot de produção que chama `pal_fs_init(NULL)` tende a registrar `USB_UNAVAILABLE` no Dolphin porque o dispositivo não está disponível. Esse marcador não representa uma falha de `libfat` na Wii.

Não marque M2, M7 ou M8 como validados para USB com base em SD virtual, fixture sintética ou boot Dolphin.

## Requisitos para o caminho real

1. O HBC precisa rodar usando IOS58 para a via USB 2.0 do homebrew; o [histórico do HBC](https://wiibrew.org/wiki/Hbc) registra suporte a IOS58 a partir da versão 1.0.8. Confirme o IOS mostrado pelo HBC na Wii de teste.
2. Empacote a aplicação no formato HBC (`apps/<app>/boot.dol` e `meta.xml`). O HBC 1.0.8 foi a primeira versão com suporte a IOS58. Confirme `IOS_GetVersion() == 58` dentro do app após o launch; não dependa de `<no_ios_reload/>` para preservar o IOS em todas as versões. O HBC 1.1.0+ recarrega IOS e documenta `<ahb_access/>` para manter AHBPROT quando necessário.
3. Use um único dispositivo USB mass storage no ensaio inicial. O contrato atual de `PAL_FS` usa a interface global `__io_usbstorage` e não especifica seleção entre vários discos.
4. Formate o disco em FAT32. O código público de `libfat` reconhece FAT12/16/32; o [guia de compatibilidade Wii](https://wii.hacks.guide/dosanddonts) recomenda FAT32 e não recomenda exFAT ou NTFS para USB. FAT32 limita um arquivo a 4 GiB.
5. Na Wii real, registre a versão do IOS, o resultado de `fatMountSimple("usb", &__io_usbstorage)`, a leitura e o hash/tamanho de um arquivo conhecido, leituras longas/streaming, vazão, duração de frame, erros, desconexão e remontagem. O boot atual ainda não reporta `IOS_GetVersion()`.
6. Registre cabo/alimentação do HDD e a porta usada. Se um teste falhar, separe falha de IOS/enumeração, montagem FAT, leitura de arquivo e streaming; não resuma tudo como “USB falhou”.

## Próximo teste de hardware

Criar o pacote HBC, confirmar IOS58 no HBC, conectar um HDD FAT32 com uma fixture pequena e dados fornecidos pelo jogador, iniciar o `boot.dol` pelo HBC e capturar os marcadores de mount/read. Depois disso, executar leitura sustentada e ciclo controlado de desconexão/remontagem. Até esse teste existir, a camada USB permanece pendente mesmo que o parser e a cena sintética passem no Dolphin.

## Fontes

- [Dolphin Wiki: Homebrew Channel e falta de USB storage](https://wiki.dolphin-emu.org/index.php?title=Homebrew_Channel)
- [Dolphin IOS emulation: dispositivos USB pendentes](https://github.com/dolphin-emu/dolphin/blob/master/Source/Core/Core/IOS/IOS.cpp#L3143-L3158)
- [WiiBrew: IOS58](https://wiibrew.org/wiki/IOS58)
- [WiiBrew: Homebrew Channel](https://wiibrew.org/wiki/Hbc)
- [WiiBrew: detalhes de `meta.xml` e mudança de reload/AHBPROT](https://wiibrew.org/wiki/HBC#Optional_meta.xml_XML_nodes)
- [devkitPro/libfat: interfaces Wii](https://github.com/devkitPro/libfat/blob/master/source/disc.c#L483-L525)
- [devkitPro/libogc: USB storage](https://github.com/devkitPro/libogc/blob/master/libogc/usbstorage.c)
- [Wii Hacks Guide: FAT32 e dispositivos USB](https://wii.hacks.guide/dosanddonts)
