/*****************************************************************************
 * Arquivo     : LGFX_ST7789.hpp
 * Projeto     : Flip Clock ESP32-S3 (relógio estilo "flip" mecânico)
 * Autor       : Epaminondas de Souza Lage (com apoio do Claude)
 * Licença     : MIT
 *
 * Propósito
 *   Configurar a biblioteca LovyanGFX para a tela IPS de 1,14" (135 x 240,
 *   controlador ST7789) ligada a um ESP32-S3 Supermini pelo barramento SPI.
 *   Este é o único arquivo que precisa ser alterado se a fiação for outra.
 *
 * Funcionalidades
 *   - Barramento SPI2 (FSPI) do ESP32-S3 a 40 MHz, com DMA automático.
 *   - Painel ST7789 135x240 com os deslocamentos (offset) de memória
 *     corretos para os módulos de 1,14" (52 px em X, 40 px em Y).
 *   - Luz de fundo (BLK) controlada por PWM, permitindo ajustar o brilho
 *     com tft.setBrightness(0..255).
 *
 * Ligação da tela (Tela -> ESP32-S3 Supermini)
 *   GND -> GND | VCC -> 3V3 | SCL -> GPIO13 | SDA -> GPIO12
 *   RES -> GPIO11 | DC -> GPIO10 | CS -> GPIO9 | BLK -> GPIO8
 *
 * Dicas de ajuste
 *   - Cores trocadas (azul no lugar de vermelho): inverta cfg.rgb_order.
 *   - Cores em negativo: troque cfg.invert (true/false).
 *   - Imagem deslocada ou com faixa de "lixo" na borda: ajuste
 *     cfg.offset_x / cfg.offset_y (alguns módulos usam 53/40 ou 52/40).
 *****************************************************************************/
#pragma once

#define LGFX_USE_V1          // Usa a API v1 da LovyanGFX
#include <LovyanGFX.hpp>

/* ---------------------------------------------------------------------------
 * Mapa de pinos (GPIO do ESP32-S3). Altere aqui se a sua ligação for outra.
 * ------------------------------------------------------------------------- */
#define TFT_PIN_SCLK  13     // SCL da tela  -> clock SPI
#define TFT_PIN_MOSI  12     // SDA da tela  -> dados SPI (MOSI)
#define TFT_PIN_RST   11     // RES da tela  -> reset do controlador
#define TFT_PIN_DC    10     // DC  da tela  -> seleção dado/comando
#define TFT_PIN_CS     9     // CS  da tela  -> chip select
#define TFT_PIN_BL     8     // BLK da tela  -> luz de fundo (PWM)

/* ---------------------------------------------------------------------------
 * Classe LGFX: descreve o hardware para a LovyanGFX.
 * Uma instância desta classe (ex.: "static LGFX tft;") é a tela pronta para uso.
 * ------------------------------------------------------------------------- */
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7789 _panel_instance;   // Controlador do painel
  lgfx::Bus_SPI      _bus_instance;     // Barramento SPI
  lgfx::Light_PWM    _light_instance;   // Luz de fundo por PWM

public:
  LGFX(void)
  {
    /* ----------------------- Configuração do barramento SPI -------------- */
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host    = SPI2_HOST;        // FSPI: o SPI de uso geral do ESP32-S3
      cfg.spi_mode    = 0;                // ST7789 trabalha em modo 0
      cfg.freq_write  = 40000000;         // 40 MHz para escrita (estável em fios curtos)
      cfg.freq_read   = 16000000;         // Leitura não é usada (tela sem MISO)
      cfg.spi_3wire   = true;             // Sem MISO: o SDA é só de saída
      cfg.use_lock    = true;             // Protege o barramento entre tarefas
      cfg.dma_channel = SPI_DMA_CH_AUTO;  // DMA escolhido automaticamente
      cfg.pin_sclk    = TFT_PIN_SCLK;
      cfg.pin_mosi    = TFT_PIN_MOSI;
      cfg.pin_miso    = -1;               // Não conectado
      cfg.pin_dc      = TFT_PIN_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }

    /* ----------------------- Configuração do painel ST7789 --------------- */
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           = TFT_PIN_CS;
      cfg.pin_rst          = TFT_PIN_RST;
      cfg.pin_busy         = -1;          // Não existe pino BUSY nesta tela
      cfg.panel_width      = 135;         // Largura física (retrato)
      cfg.panel_height     = 240;         // Altura física (retrato)
      cfg.offset_x         = 52;          // A RAM do ST7789 é 240x320: centraliza
      cfg.offset_y         = 40;          //   a janela de 135x240 dentro dela
      cfg.offset_rotation  = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = false;       // Sem leitura de pixels
      cfg.invert           = true;        // Painéis IPS ST7789 precisam de inversão
      cfg.rgb_order        = false;       // false = RGB
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = false;       // SPI exclusivo da tela
      _panel_instance.config(cfg);
    }

    /* ----------------------- Configuração da luz de fundo ---------------- */
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = TFT_PIN_BL;
      cfg.invert      = false;            // Nível alto = luz acesa
      cfg.freq        = 44100;            // Frequência do PWM (sem cintilação visível)
      cfg.pwm_channel = 7;                // Canal LEDC reservado para a luz de fundo
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }

    setPanel(&_panel_instance);
  }
};
