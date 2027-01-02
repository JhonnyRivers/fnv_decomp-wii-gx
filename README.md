# fnv_decomp-wii-gx

Port experimental de Fallout: New Vegas para Nintendo Wii, baseado em [fnv_decomp](https://github.com/momusdigital/fnv_decomp). O projeto adapta o código descompilado da versão PC 1.4.0.525 para PowerPC Broadway, GX e libogc.

**Estado atual** · O bootstrap inicia no Dolphin. A adaptação do motor e a integração dos subsistemas continuam em andamento. Ainda não há versão jogável.

## Estrutura

| Caminho | Conteúdo |
| --- | --- |
| `platform/wii/` | Bootstrap, compatibilidade e abstração da plataforma |
| `src/` e `include/` | Código descompilado e declarações herdadas |
| `tools/` | Ferramentas de build, sondagem e execução |
| `docs/adr/` | Decisões arquiteturais |
| [PROGRESS.md](PROGRESS.md) | Estado, critérios e evidências de cada etapa |
| [docs/handoffs/](docs/handoffs/) | Registros de continuidade entre sessões |

## Compilar e testar

Instale devkitPro com devkitPPC e libogc 3.x. No terminal MSYS2/devkitPro, a partir da raiz do projeto, execute

```sh
make -f Makefile.wii
bash tools/run_dolphin.sh --profile expanded --timeout 8
```

No Windows, com Dolphin instalado, também é possível executar

```powershell
powershell -ExecutionPolicy Bypass -File tools/run_dolphin.ps1 -Profile expanded -TimeoutSec 8
```

O build gera `build/fnv_wii.dol` e `build/fnv_wii.elf`. O runner usa um perfil isolado em `build/wii/dolphin-user/`. Consulte o log em `build/wii/osreport.log`. O perfil `expanded` amplia a memória emulada para desenvolvimento. Use `retail` para testar os limites normais.

Para verificar os marcadores de um log já gerado

```powershell
powershell -ExecutionPolicy Bypass -File tools/check_wii_log.ps1 -Log build/wii/osreport.log
```

Para validar a cena sintética e a leitura de pixels GX no Dolphin, compile com
`make -B -f Makefile.wii DEV_SD=1` e execute

```powershell
powershell -ExecutionPolicy Bypass -File tools/test_dolphin_world.ps1 -Profile expanded
powershell -ExecutionPolicy Bypass -File tools/test_dolphin_world.ps1 -Profile retail
```

Os testes usam um perfil isolado com acesso EFB e cópias imediatas habilitados.
Sem essa configuração, a leitura de pixels pode retornar zeros no Dolphin.
Para voltar ao build normal, execute `make -B -f Makefile.wii`.

A sondagem de M1 compila cada unidade de `src/bscore` separadamente. Ela retorna código 1 enquanto houver falhas e grava os resultados em `build/wii/bscore-probe/`.

```powershell
powershell -ExecutionPolicy Bypass -File tools/wii_probe_bscore.ps1
```

## Direção do projeto

1. **Fase A** · Compilar o motor e obter um primeiro fluxo jogável no Dolphin com memória expandida.
   
2. **Fase B** · Ajustar memória, streaming e desempenho para o Wii real.

As decisões estão nos [ADRs](docs/adr/). O [README original](README.upstream.md) conserva as instruções e os créditos do projeto de origem.

## Dados e licença

O repositório não distribui executáveis ou assets do jogo. Use sua própria cópia legítima e respeite os direitos dos titulares. A licença CC0 1.0 cobre as contribuições disponibilizadas sob essa licença. Dependências mantêm suas próprias licenças. Consulte [LICENSE](LICENSE), [CREDITS.md](CREDITS.md) e os avisos legais do [projeto de origem](README.upstream.md#legal).

Projeto independente, sem afiliação ou endosso dos titulares das marcas.
