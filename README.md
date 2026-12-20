# Flip Clock ESP32-S3

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-Arduino-00599C?logo=cplusplus&logoColor=white" alt="C++ / Arduino">
  <img src="https://img.shields.io/badge/IDE-Arduino-00878F?logo=arduino&logoColor=white" alt="Arduino IDE">
  <img src="https://img.shields.io/badge/MCU-ESP32--S3%20Supermini-E7352C?logo=espressif&logoColor=white" alt="ESP32-S3 Supermini">
  <img src="https://img.shields.io/badge/Tela-ST7789%201%2C14%22%20135%C3%97240-555555" alt="Tela ST7789 1,14 polegada 135x240">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/LVGL-8.3.11-343839" alt="LVGL 8.3.11">
  <img src="https://img.shields.io/badge/LovyanGFX-SPI%2040%20MHz%20%2B%20DMA-0F7DC2" alt="LovyanGFX">
  <img src="https://img.shields.io/badge/Wi--Fi-2%2C4%20GHz-1E88E5?logo=wifi&logoColor=white" alt="Wi-Fi 2,4 GHz">
  <img src="https://img.shields.io/badge/Hora-NTP%20%2B%20fuso%20POSIX-2E7D32" alt="Hora por NTP com fuso POSIX">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-yellow" alt="Licença MIT">
  <img src="https://img.shields.io/badge/docs-portugu%C3%AAs-009C3B" alt="Documentação em português">
  <img src="https://img.shields.io/badge/status-falta%20teste%20na%20placa-orange" alt="Status: falta teste na placa">
  <img src="https://img.shields.io/github/last-commit/Epaminondaslage/flip-clock" alt="Último commit">
  <img src="https://img.shields.io/github/repo-size/Epaminondaslage/flip-clock" alt="Tamanho do repositório">
</p>

Relógio de mesa com dígitos que viram como as plaquetas de um relógio flip mecânico. Roda num **ESP32-S3 Supermini** com tela IPS de **1,14" (135 × 240, ST7789)**, busca a hora na internet por **NTP** e anima cada troca de dígito com a **LVGL 8.3.11**, desenhando na tela pela **LovyanGFX**.

<p align="center">
  <img src="docs/flip.gif" alt="Animação da virada de 09:59 para 10:00" width="480"><br>
  <em>Virada de 09:59 para 10:00, quadro a quadro, gerada pela própria interface do firmware (ver <a href="#validação">Validação</a>).</em>
</p>

<p align="center">
  <img src="docs/tela-0959.png" alt="Tela às 09:59" width="360">
  <img src="docs/tela-1000.png" alt="Tela às 10:00" width="360">
</p>

---

## Sumário

1. [Funcionalidades](#funcionalidades)
2. [Hardware](#hardware)
3. [Ligação](#ligação)
4. [Arquitetura do firmware](#arquitetura-do-firmware)
5. [Como a animação funciona](#como-a-animação-funciona)
6. [Arquivos do projeto](#arquivos-do-projeto)
7. [Instalação no Arduino IDE](#instalação-no-arduino-ide)
8. [Configuração](#configuração)
9. [Ajustes da tela](#ajustes-da-tela)
10. [Fontes](#fontes)
11. [Solução de problemas](#solução-de-problemas)
12. [Validação](#validação)
13. [Créditos e licença](#créditos-e-licença)

---

## Funcionalidades

- **Hora automática** por NTP (NTP.br, pool.ntp.org e Google), sem acerto manual.
- **Fuso horário POSIX** configurável; o padrão é Brasília (`<-03>3`). Horário de verão, onde existir, é tratado pela própria libc.
- **Animação de flip em duas fases** para cada dígito, com sombreamento da plaqueta e ilusão de perspectiva.
- **Cascata**: quando vários dígitos mudam juntos (ex.: 09:59 → 10:00), eles viram da direita para a esquerda, com 90 ms entre um e outro.
- **Dois-pontos piscando** a cada segundo.
- **Barra de segundos** fina abaixo dos cartões.
- **Linha de informações**: data em português (`Qui, 17 Dez 2026`), segundos, AM/PM no modo 12 h e ícone de Wi-Fi (âmbar conectado, vermelho desconectado).
- **Modo 24 h ou 12 h**.
- **Brilho noturno**: luz de fundo reduzida entre 22:00 e 05:59 (horários ajustáveis).
- **Reconexão automática** do Wi-Fi, com nova tentativa a cada 10 s.
- **Mensagens de estado** na tela durante a inicialização:

<p align="center">
  <img src="docs/tela-conectando.png" alt="Conectando ao Wi-Fi" width="300">
  <img src="docs/tela-sincronizando.png" alt="Sincronizando hora" width="300">
</p>

## Hardware

| Item | Detalhe |
| --- | --- |
| Microcontrolador | ESP32-S3 Supermini (Wi-Fi 2,4 GHz, USB-C nativo) |
| Tela | IPS 1,14" 135 × 240, controlador ST7789, interface SPI |
| Bateria (opcional) | LiPo 3,7 V 500 mAh, ligada aos pads B+/B− do verso da placa |
| Chave (opcional) | Chave deslizante SPDT (ex.: SS12D00) no fio positivo da bateria |
| Fios | Jumpers curtos ou fios finos soldados (o SPI roda a 40 MHz) |

## Ligação

![Diagrama de ligação](docs/ligacao.svg)

| Tela | ESP32-S3 Supermini | Função |
| --- | --- | --- |
| GND | GND | Terra |
| VCC | 3V3 | Alimentação 3,3 V |
| SCL | GPIO13 | Clock SPI |
| SDA | GPIO12 | Dados SPI (MOSI) |
| RES | GPIO11 | Reset do ST7789 |
| DC | GPIO10 | Seleção dado/comando |
| CS | GPIO9 | Chip select |
| BLK | GPIO8 | Luz de fundo (PWM) |

| Bateria | ESP32-S3 Supermini |
| --- | --- |
| + (vermelho), passando pela chave | Pad B+ (verso) |
| − (preto) | Pad B− (verso) |

> Os pinos ficam todos em `LGFX_ST7789.hpp`. Se a sua ligação for outra, altere só esse arquivo.

## Arquitetura do firmware

![Arquitetura do firmware](docs/arquitetura.svg)

```mermaid
sequenceDiagram
    participant Boot as setup()
    participant WiFi as Wi-Fi
    participant NTP as SNTP
    participant Clock as clock_timer_cb (100 ms)
    participant Card as Cartões flip
    participant LVGL as LVGL + LovyanGFX
    Boot->>LVGL: display_init() e ui_create()
    Boot->>WiFi: WiFi.begin() (sem bloquear)
    WiFi-->>Boot: conectado (wifi_watch_timer_cb)
    Boot->>NTP: configTzTime(TIMEZONE, servidores)
    NTP-->>Clock: time() passa a ser válido
    Clock->>Card: primeira hora: mostra direto, sem animar
    loop a cada segundo
        Clock->>Card: dígitos que mudaram -> card_flip_start()
        Card->>LVGL: lv_anim de 600 ms (fase 1 + fase 2)
        Clock->>LVGL: dois-pontos, barra, data, brilho
    end
```

O `loop()` só chama `lv_timer_handler()`. Todo o trabalho acontece em dois timers da LVGL:

| Timer | Período | O que faz |
| --- | --- | --- |
| `clock_timer_cb` | 100 ms | Lê a hora local; quando o segundo muda, dispara as viradas, pisca o dois-pontos, atualiza barra, segundos, data e brilho. |
| `wifi_watch_timer_cb` | 1 s | Acompanha o Wi-Fi, inicia o NTP na primeira conexão, pinta o ícone e pede reconexão se cair. |

## Como a animação funciona

![Anatomia de um cartão](docs/anatomia-cartao.svg)

Cada dígito é um cartão com **quatro metades sobrepostas**, todas objetos da LVGL:

| Camada | Em repouso | Durante a virada |
| --- | --- | --- |
| Metade fixa de cima | dígito atual | dígito **novo** (escondido atrás da plaqueta) |
| Metade fixa de baixo | dígito atual | dígito **antigo** (até ser coberto) |
| Plaqueta de cima | oculta | dígito antigo; **encolhe** até a dobradiça (fase 1) |
| Plaqueta de baixo | oculta | dígito novo; **cresce** a partir da dobradiça (fase 2) |

Cada metade tem um rótulo com a altura do cartão inteiro; como a LVGL recorta os filhos na área do pai, a metade de cima mostra só a parte de cima do algarismo e vice-versa. Uma única `lv_anim` vai de 0 a 2048 em 600 ms:

- **0 a 1023 (fase 1)**: a plaqueta de cima perde altura com aceleração (`ease_in`), o algarismo desliza metade do caminho em direção à dobradiça e a cor escurece.
- **1024 a 2048 (fase 2)**: a plaqueta de baixo ganha altura e freia no fim (`ease_out`), clareando até a cor normal.

No fim, as duas metades fixas passam a mostrar o dígito novo e as plaquetas são ocultadas. Se outro dígito for pedido no meio de uma virada, ele entra logo em seguida.

## Arquivos do projeto

```
flip-clock/
├── flip-clock.ino      Aplicação: Wi-Fi, NTP, interface e animação
├── secrets.example.h   Modelo do secrets.h (rede e senha do Wi-Fi)
├── LGFX_ST7789.hpp     Tela ST7789 e pinos (LovyanGFX)
├── lv_conf.h           Configuração da LVGL 8.3.11
├── font_flip_66.c      Fonte dos dígitos (Inter Bold 66 px, só 0-9)
├── font_info_16.c      Fonte da linha de informações (Inter SemiBold 16 px, com acentos)
├── docs/               Diagramas, telas e animação usados neste README
├── LICENSE
└── README.md
```

## Instalação no Arduino IDE

1. **Core do ESP32**: em *Arquivo → Preferências → URLs adicionais*, adicione
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
   e instale **esp32 by Espressif Systems** no Gerenciador de Placas.
2. **Bibliotecas** (Gerenciador de Bibliotecas):
   - **lvgl**, versão **8.3.11** exatamente (a 9.x tem outra API e não compila este código);
   - **LovyanGFX**, versão atual.
3. **lv_conf.h**: copie `lv_conf.h` para a pasta de bibliotecas, **ao lado** da pasta `lvgl`:
   ```
   Documentos/Arduino/libraries/lv_conf.h
   Documentos/Arduino/libraries/lvgl/
   ```
   A LVGL procura esse arquivo fora da pasta dela; a cópia na pasta do sketch sozinha não basta.
4. **Abra** `flip-clock.ino` (a pasta precisa se chamar `flip-clock`, como o repositório).
5. **Wi-Fi e fuso**: copie `secrets.example.h` para `secrets.h`, na mesma pasta, e preencha `WIFI_SSID` e `WIFI_PASS` na cópia. O `secrets.h` está no `.gitignore`, então a senha não vai para o repositório. Se quiser, ajuste também `TIMEZONE` no topo do `.ino`.
6. **Placa** (menu *Ferramentas*):

   | Opção | Valor |
   | --- | --- |
   | Placa | ESP32S3 Dev Module |
   | USB CDC On Boot | Enabled |
   | Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS) |
   | Upload Speed | 921600 |

7. **Grave**. Se a placa não aparecer na porta, segure **BOOT**, toque **RESET**, solte **BOOT** e grave de novo.
8. O **Monitor Serial** (115200) mostra a conexão, o IP e a hora sincronizada.

## Configuração

O Wi-Fi fica no `secrets.h`; o resto, no bloco **1) CONFIGURAÇÃO DO USUÁRIO** do `flip-clock.ino`:

| Constante | Padrão | Descrição |
| --- | --- | --- |
| `WIFI_SSID` / `WIFI_PASS` | `NOME_DA_REDE` / `SENHA_DA_REDE` | Rede 2,4 GHz |
| `TIMEZONE` | `<-03>3` | Fuso POSIX (lista de exemplos no código) |
| `NTP_SERVER_1..3` | `a.st1.ntp.br`, `pool.ntp.org`, `time.google.com` | Servidores de hora |
| `USE_24H` | `true` | `false` para 12 h com AM/PM |
| `BRIGHTNESS_DAY` / `BRIGHTNESS_NIGHT` | `200` / `40` | Brilho (0 a 255) |
| `NIGHT_START_HOUR` / `NIGHT_END_HOUR` | `22` / `6` | Janela do modo noturno |
| `FLIP_TIME_MS` | `600` | Duração de uma virada |
| `FLIP_STAGGER_MS` | `90` | Atraso entre dígitos na cascata |

Cores ficam no bloco **3) CORES** e a geometria dos cartões no bloco **2)**.

**Exemplos de fuso** (o sinal é invertido em relação ao UTC):

| Local | `TIMEZONE` |
| --- | --- |
| Brasília, São Paulo, Belo Horizonte | `<-03>3` |
| Manaus, Cuiabá, Porto Velho | `<-04>4` |
| Rio Branco | `<-05>5` |
| Fernando de Noronha | `<-02>2` |
| Lisboa | `WET0WEST,M3.5.0/1,M10.5.0` |
| Nova York | `EST5EDT,M3.2.0,M11.1.0` |

## Ajustes da tela

Em `LGFX_ST7789.hpp`:

| Sintoma | Ajuste |
| --- | --- |
| Cores em negativo | trocar `cfg.invert` |
| Vermelho e azul trocados | trocar `cfg.rgb_order` |
| Imagem deslocada ou faixa de "lixo" na borda | ajustar `cfg.offset_x` / `cfg.offset_y` (52/40 é o comum; alguns módulos usam 53/40) |
| Tela de cabeça para baixo | em `display_init()`, trocar `tft.setRotation(1)` por `tft.setRotation(3)` |
| Imagem com ruído | baixar `cfg.freq_write` para 27 MHz ou 20 MHz |

## Fontes

As duas fontes foram geradas a partir da família **Inter** com o [lv_font_conv](https://github.com/lvgl/lv_font_conv). Para mudar o tamanho dos dígitos:

```bash
npx lv_font_conv --font Inter-Bold.otf --size 66 --bpp 4 --format lvgl \
  --range 0x30-0x39 --no-compress --lv-include lvgl.h -o font_flip_66.c
```

Se mudar o tamanho, ajuste `CARD_W`, `CARD_H`, `HALF_H` e `DIGIT_LINE_H` (altura de linha que aparece no fim do `.c` gerado).

## Solução de problemas

| Problema | Causa provável |
| --- | --- |
| `lv_conf.h: No such file` ou erros de configuração da LVGL | `lv_conf.h` não foi copiado para `libraries/` |
| Muitos erros de API (`lv_disp_drv_t` desconhecido etc.) | LVGL 9.x instalada; volte para a **8.3.11** |
| Tela preta | Luz de fundo (BLK/GPIO8) sem ligação, ou VCC/GND trocados |
| Fica em "Conectando ao Wi-Fi..." | SSID/senha errados ou rede só de 5 GHz |
| Fica em "Sincronizando hora..." | A rede bloqueia NTP (porta UDP 123) |
| Hora com 3 h de diferença | `TIMEZONE` errado; lembre que `<-03>3` tem o sinal invertido |
| Porta serial não aparece | `USB CDC On Boot` desativado, ou cabo só de carga |

## Validação

- A interface (cartões, animação, barra, textos e fontes) foi compilada sem avisos e executada no PC contra o código-fonte da **LVGL 8.3.11**, com a tela, o Wi-Fi e o relógio simulados. As imagens e a animação deste README saíram dessa simulação, com o mesmo `flip-clock.ino`.
- Os campos de configuração usados em `LGFX_ST7789.hpp` foram conferidos no código-fonte da LovyanGFX 1.3.1.
- A compilação completa para o ESP32-S3 foi feita com o `arduino-cli`, usando as opções de placa deste README: core **esp32 4.0.0**, **LVGL 8.3.11** e **LovyanGFX 1.3.1**. O programa ocupa 1.137.115 bytes de flash (36%) e 114.300 bytes de RAM em variáveis globais (34%). Não houve avisos nos arquivos do projeto.
- O teste no hardware (gravação e funcionamento na placa) ainda precisa ser feito.

## Créditos e licença

- Ideia e lista de hardware inspiradas no projeto de relógio flip publicado pelo [Tiny Gadget Deals](https://tinygadgetdeals.netlify.app/projects/flip-clock). Este código foi escrito do zero e não usa o código original.
- Fontes derivadas da [Inter](https://rsms.me/inter/), © The Inter Project Authors, licença SIL Open Font License 1.1.
- [LVGL](https://lvgl.io) (MIT) e [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (FreeBSD).
- Código deste repositório: licença MIT (ver `LICENSE`). Autor: Epaminondas de Souza Lage.
