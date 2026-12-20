/*****************************************************************************
 * Arquivo     : lv_conf.h
 * Projeto     : Flip Clock ESP32-S3 (relógio estilo "flip" mecânico)
 * Autor       : Epaminondas de Souza Lage (com apoio do Claude)
 * Licença     : MIT
 *
 * Propósito
 *   Configuração da LVGL v8.3.11 para este relógio. Só as opções que diferem
 *   do padrão (ou que importam para o projeto) estão aqui; todas as demais
 *   são preenchidas automaticamente pelo lv_conf_internal.h da própria LVGL.
 *
 * Onde colocar este arquivo (IMPORTANTE)
 *   A LVGL procura o lv_conf.h FORA da pasta dela. No Arduino IDE, copie este
 *   arquivo para a pasta de bibliotecas, ao lado da pasta "lvgl":
 *       Documentos/Arduino/libraries/lv_conf.h
 *       Documentos/Arduino/libraries/lvgl/
 *   Manter uma cópia na pasta do sketch não atrapalha, mas não basta.
 *   No PlatformIO, use: build_flags = -D LV_CONF_INCLUDE_SIMPLE -I src
 *
 * Funcionalidades configuradas
 *   - Cor de 16 bits (RGB565), sem troca de bytes (a LovyanGFX converte).
 *   - Heap interno da LVGL de 48 kB.
 *   - Relógio de ticks da LVGL ligado ao millis() do Arduino.
 *   - Atualização de tela a cada 15 ms, para a animação de flip ficar suave.
 *   - Desenho "complexo" ligado (cantos arredondados e misturas de cor).
 *   - Fonte padrão Montserrat 14 (tem o símbolo de Wi-Fi da barra de status).
 *****************************************************************************/

/* clang-format off */
#if 1 /* Mantenha em 1 para ativar o conteúdo deste arquivo */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/*============================================================================
 * CORES
 *==========================================================================*/
/* RGB565, formato nativo do ST7789. Não ponha comentário na linha do define:
 * a LVGL cola este valor em outros nomes e o build do Arduino falha. */
#define LV_COLOR_DEPTH          16
#define LV_COLOR_16_SWAP        0    /* A LovyanGFX faz a troca de bytes no envio */
#define LV_COLOR_SCREEN_TRANSP  0    /* Sem transparência de tela                 */
#define LV_COLOR_MIX_ROUND_OFS  0
#define LV_COLOR_CHROMA_KEY     lv_color_hex(0x00ff00)

/*============================================================================
 * MEMÓRIA
 *==========================================================================*/
#define LV_MEM_CUSTOM           0                 /* Usa o heap interno da LVGL */
#define LV_MEM_SIZE             (48U * 1024U)     /* 48 kB sobram para esta tela */
#define LV_MEM_ADR              0
#define LV_MEM_BUF_MAX_NUM      16
#define LV_MEMCPY_MEMSET_STD    1                 /* memcpy/memset da libc (mais rápidos) */

/*============================================================================
 * TEMPORIZAÇÃO
 *==========================================================================*/
#define LV_DISP_DEF_REFR_PERIOD 15   /* ms entre redesenhos (~66 quadros/s no máximo) */
#define LV_INDEV_DEF_READ_PERIOD 30  /* Não há toque, mas o valor precisa existir     */

/* Ticks da LVGL vindos do millis() do Arduino: dispensa chamar lv_tick_inc(). */
#define LV_TICK_CUSTOM 1
#if LV_TICK_CUSTOM
    #define LV_TICK_CUSTOM_INCLUDE  "Arduino.h"
    #define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())
#endif

#define LV_DPI_DEF 130               /* Densidade aproximada da tela de 1,14" */

/*============================================================================
 * DESENHO
 *==========================================================================*/
#define LV_DRAW_COMPLEX 1            /* Cantos arredondados, sombras, mistura de cores */
#define LV_SHADOW_CACHE_SIZE 0
#define LV_CIRCLE_CACHE_SIZE 4
#define LV_LAYER_SIMPLE_BUF_SIZE          (16 * 1024)
#define LV_LAYER_SIMPLE_FALLBACK_BUF_SIZE (3 * 1024)
#define LV_IMG_CACHE_DEF_SIZE 0
#define LV_GRADIENT_MAX_STOPS 2
#define LV_GRAD_CACHE_DEF_SIZE 0
#define LV_DITHER_GRADIENT 0
#define LV_DISP_ROT_MAX_BUF (10*1024)

/* Sem aceleradores gráficos externos */
#define LV_USE_GPU_STM32_DMA2D 0
#define LV_USE_GPU_SWM341_DMA2D 0
#define LV_USE_GPU_NXP_PXP 0
#define LV_USE_GPU_NXP_VG_LITE 0
#define LV_USE_GPU_SDL 0

/*============================================================================
 * LOG, DEPURAÇÃO E MONITORES
 *==========================================================================*/
#define LV_USE_LOG 0                 /* Ligue (1) só para depurar a LVGL            */
#define LV_USE_ASSERT_NULL          1
#define LV_USE_ASSERT_MALLOC        1
#define LV_USE_ASSERT_STYLE         0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ           0
#define LV_USE_PERF_MONITOR 0        /* Mostra FPS/CPU no canto se for 1            */
#define LV_USE_MEM_MONITOR  0
#define LV_USE_REFR_DEBUG   0

/*============================================================================
 * OUTROS
 *==========================================================================*/
#define LV_SPRINTF_CUSTOM 0
#define LV_SPRINTF_USE_FLOAT 0
#define LV_USE_USER_DATA 1
#define LV_ENABLE_GC 0

/* Atributos de compilador (padrões servem para o ESP32) */
#define LV_BIG_ENDIAN_SYSTEM 0
#define LV_ATTRIBUTE_TICK_INC
#define LV_ATTRIBUTE_TIMER_HANDLER
#define LV_ATTRIBUTE_FLUSH_READY
#define LV_ATTRIBUTE_MEM_ALIGN_SIZE 1
#define LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_LARGE_CONST
#define LV_ATTRIBUTE_LARGE_RAM_ARRAY
#define LV_ATTRIBUTE_FAST_MEM
#define LV_ATTRIBUTE_DMA
#define LV_EXPORT_CONST_INT(int_value) struct _silence_gcc_warning
#define LV_USE_LARGE_COORD 0

/*============================================================================
 * FONTES
 *   As fontes grandes dos dígitos e a fonte da barra de informações são
 *   arquivos .c próprios na pasta do sketch (font_flip_66.c e
 *   font_info_16.c). Aqui ficam só as fontes internas da LVGL.
 *==========================================================================*/
#define LV_FONT_MONTSERRAT_8  0
#define LV_FONT_MONTSERRAT_10 0
#define LV_FONT_MONTSERRAT_12 0
#define LV_FONT_MONTSERRAT_14 1      /* Fonte padrão; traz o símbolo LV_SYMBOL_WIFI */
#define LV_FONT_MONTSERRAT_16 0
#define LV_FONT_MONTSERRAT_18 0
#define LV_FONT_MONTSERRAT_20 0
#define LV_FONT_MONTSERRAT_22 0
#define LV_FONT_MONTSERRAT_24 0
#define LV_FONT_MONTSERRAT_26 0
#define LV_FONT_MONTSERRAT_28 0
#define LV_FONT_MONTSERRAT_30 0
#define LV_FONT_MONTSERRAT_32 0
#define LV_FONT_MONTSERRAT_34 0
#define LV_FONT_MONTSERRAT_36 0
#define LV_FONT_MONTSERRAT_38 0
#define LV_FONT_MONTSERRAT_40 0
#define LV_FONT_MONTSERRAT_42 0
#define LV_FONT_MONTSERRAT_44 0
#define LV_FONT_MONTSERRAT_46 0
#define LV_FONT_MONTSERRAT_48 0
#define LV_FONT_MONTSERRAT_12_SUBPX      0
#define LV_FONT_MONTSERRAT_28_COMPRESSED 0
#define LV_FONT_DEJAVU_16_PERSIAN_HEBREW 0
#define LV_FONT_SIMSUN_16_CJK            0
#define LV_FONT_UNSCII_8  0
#define LV_FONT_UNSCII_16 0
#define LV_FONT_CUSTOM_DECLARE
#define LV_FONT_DEFAULT &lv_font_montserrat_14
#define LV_FONT_FMT_TXT_LARGE 0
#define LV_USE_FONT_COMPRESSED 0
#define LV_USE_FONT_SUBPX 0

/*============================================================================
 * TEXTO
 *==========================================================================*/
#define LV_TXT_ENC LV_TXT_ENC_UTF8   /* Fontes e textos em UTF-8 (acentos do "Sáb") */
#define LV_TXT_BREAK_CHARS " ,.;:-_"
#define LV_TXT_LINE_BREAK_LONG_LEN 0
#define LV_TXT_COLOR_CMD "#"
#define LV_USE_BIDI 0
#define LV_USE_ARABIC_PERSIAN_CHARS 0

/*============================================================================
 * WIDGETS (só o necessário fica ligado, para economizar flash)
 *==========================================================================*/
#define LV_USE_ARC        0
#define LV_USE_BAR        1          /* Barra de progresso dos segundos */
#define LV_USE_BTN        0
#define LV_USE_BTNMATRIX  0
#define LV_USE_CANVAS     0
#define LV_USE_CHECKBOX   0
#define LV_USE_DROPDOWN   0
#define LV_USE_IMG        1
#define LV_USE_LABEL      1          /* Dígitos e textos */
#if LV_USE_LABEL
    #define LV_LABEL_TEXT_SELECTION 0
    #define LV_LABEL_LONG_TXT_HINT  0
#endif
#define LV_USE_LINE       0
#define LV_USE_ROLLER     0
#define LV_USE_SLIDER     0
#define LV_USE_SWITCH     0
#define LV_USE_TEXTAREA   0
#define LV_USE_TABLE      0

/* Widgets extras desligados */
#define LV_USE_ANIMIMG    0
#define LV_USE_CALENDAR   0
#define LV_USE_CHART      0
#define LV_USE_COLORWHEEL 0
#define LV_USE_IMGBTN     0
#define LV_USE_KEYBOARD   0
#define LV_USE_LED        0
#define LV_USE_LIST       0
#define LV_USE_MENU       0
#define LV_USE_METER      0
#define LV_USE_MSGBOX     0
#define LV_USE_SPAN       0
#define LV_USE_SPINBOX    0
#define LV_USE_SPINNER    0
#define LV_USE_TABVIEW    0
#define LV_USE_TILEVIEW   0
#define LV_USE_WIN        0

/*============================================================================
 * TEMAS E LAYOUTS
 *==========================================================================*/
#define LV_USE_THEME_DEFAULT 1
#if LV_USE_THEME_DEFAULT
    #define LV_THEME_DEFAULT_DARK 1           /* Tema escuro */
    #define LV_THEME_DEFAULT_GROW 0
    #define LV_THEME_DEFAULT_TRANSITION_TIME 0
#endif
#define LV_USE_THEME_BASIC 0
#define LV_USE_THEME_MONO  0
#define LV_USE_FLEX 0                         /* Layout manual por coordenadas */
#define LV_USE_GRID 0

/*============================================================================
 * BIBLIOTECAS DE TERCEIROS E EXTRAS (todas desligadas)
 *==========================================================================*/
#define LV_USE_FS_STDIO 0
#define LV_USE_FS_POSIX 0
#define LV_USE_FS_WIN32 0
#define LV_USE_FS_FATFS 0
#define LV_USE_FS_LITTLEFS 0
#define LV_USE_PNG 0
#define LV_USE_BMP 0
#define LV_USE_SJPG 0
#define LV_USE_GIF 0
#define LV_USE_QRCODE 0
#define LV_USE_FREETYPE 0
#define LV_USE_TINY_TTF 0
#define LV_USE_RLOTTIE 0
#define LV_USE_FFMPEG 0
#define LV_USE_SNAPSHOT 0
#define LV_USE_MONKEY 0
#define LV_USE_GRIDNAV 0
#define LV_USE_FRAGMENT 0
#define LV_USE_IMGFONT 0
#define LV_USE_MSG 0
#define LV_USE_IME_PINYIN 0

/*============================================================================
 * EXEMPLOS E DEMOS (não compilar)
 *==========================================================================*/
#define LV_BUILD_EXAMPLES 0
#define LV_USE_DEMO_WIDGETS 0
#define LV_USE_DEMO_KEYPAD_AND_ENCODER 0
#define LV_USE_DEMO_BENCHMARK 0
#define LV_USE_DEMO_STRESS 0
#define LV_USE_DEMO_MUSIC 0

#endif /* LV_CONF_H */
#endif /* Fim do "#if 1" */
