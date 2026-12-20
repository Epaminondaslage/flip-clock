/*****************************************************************************
 * Arquivo     : flip-clock.ino
 * Projeto     : Flip Clock ESP32-S3 (relógio estilo "flip" mecânico)
 * Autor       : Epaminondas de Souza Lage (com apoio do Claude)
 * Versão      : 1.0.0  (dezembro de 2026)
 * Licença     : MIT
 *
 * Descrição da aplicação
 *   Relógio de mesa com dígitos que "viram" como as plaquetas de um relógio
 *   flip mecânico. Roda em um ESP32-S3 Supermini com uma tela IPS de 1,14"
 *   (135 x 240, ST7789) em modo paisagem. A hora vem da internet por NTP,
 *   então o relógio nunca precisa ser acertado à mão.
 *
 * Propósito
 *   Ser uma implementação própria, totalmente comentada, do relógio flip:
 *   firmware simples de estudar, alterar e reaproveitar em aulas ou em outros
 *   projetos com ESP32 + LVGL + LovyanGFX.
 *
 * Funcionalidades
 *   - Conexão Wi-Fi no modo estação, com reconexão automática.
 *   - Hora por NTP (servidores do NTP.br, pool.ntp.org e Google), com fuso
 *     horário no formato POSIX (horário de verão tratado pela libc).
 *   - Quatro cartões HH:MM com animação de flip em duas fases feita na LVGL:
 *       fase 1: a metade de cima do dígito antigo dobra para baixo;
 *       fase 2: a metade de baixo do dígito novo desce até se apoiar.
 *     O efeito de perspectiva é simulado com recorte, deslocamento do
 *     dígito e sombreamento progressivo da plaqueta.
 *   - Dígitos que mudam juntos viram em cascata (direita para a esquerda).
 *   - Dois-pontos piscando a cada segundo.
 *   - Barra fina de segundos e linha de informações com data em português,
 *     segundos, AM/PM (modo 12 h) e indicador de Wi-Fi.
 *   - Modo 24 h ou 12 h, e brilho reduzido automaticamente à noite.
 *   - Mensagens de estado na tela enquanto conecta e sincroniza.
 *
 * Hardware
 *   - ESP32-S3 Supermini
 *   - Tela IPS 1,14" 135x240 ST7789 (pinos em LGFX_ST7789.hpp)
 *   - Opcional: bateria LiPo 3,7 V nos pads B+/B- com chave liga/desliga
 *
 * Arquivos do projeto (todos na mesma pasta do sketch)
 *   flip-clock.ino    -> este arquivo (aplicação)
 *   secrets.example.h -> modelo do secrets.h (Wi-Fi; copie e preencha)
 *   LGFX_ST7789.hpp   -> configuração da tela e dos pinos
 *   lv_conf.h         -> configuração da LVGL (copie também para libraries/)
 *   font_flip_66.c    -> fonte dos dígitos grandes (Inter Bold, 66 px)
 *   font_info_16.c    -> fonte da linha de informações (Inter SemiBold, 16 px)
 *
 * Bibliotecas
 *   - LVGL 8.3.11 (exatamente esta versão; a API da 9.x é diferente)
 *   - LovyanGFX (versão atual)
 *
 * Arduino IDE
 *   Placa: ESP32S3 Dev Module | USB CDC On Boot: Enabled
 *   Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS) | Upload Speed: 921600
 *****************************************************************************/

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <lvgl.h>
#include "LGFX_ST7789.hpp"

/*============================================================================
 * 1) CONFIGURAÇÃO DO USUÁRIO
 *==========================================================================*/

/* Rede Wi-Fi: WIFI_SSID e WIFI_PASS ficam no secrets.h, fora do Git. */
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Falta o secrets.h: copie secrets.example.h para secrets.h e preencha a rede Wi-Fi."
#endif

/* Fuso horário no formato POSIX. O sinal é invertido em relação ao UTC:
 * "<-03>3" significa UTC-3 sem horário de verão.
 * Exemplos:
 *   "<-03>3"                          -> Brasília / São Paulo / Belo Horizonte
 *   "<-04>4"                          -> Manaus, Cuiabá, Porto Velho
 *   "<-05>5"                          -> Rio Branco
 *   "<-02>2"                          -> Fernando de Noronha
 *   "WET0WEST,M3.5.0/1,M10.5.0"       -> Lisboa
 *   "EST5EDT,M3.2.0,M11.1.0"          -> Nova York (EUA, leste)
 *   "CET-1CEST,M3.5.0,M10.5.0/3"      -> Europa central
 *   "UTC0"                            -> UTC
 */
static const char *TIMEZONE = "<-03>3";

/* Servidores NTP (o primeiro que responder é usado). */
static const char *NTP_SERVER_1 = "a.st1.ntp.br";
static const char *NTP_SERVER_2 = "pool.ntp.org";
static const char *NTP_SERVER_3 = "time.google.com";

/* Formato da hora: true = 24 h (00-23), false = 12 h (01-12 com AM/PM). */
static const bool USE_24H = true;

/* Brilho da luz de fundo (0 a 255) e horário do modo noturno. */
static const uint8_t BRIGHTNESS_DAY   = 200;
static const uint8_t BRIGHTNESS_NIGHT = 40;
static const int     NIGHT_START_HOUR = 22;   /* A partir das 22:00 ...        */
static const int     NIGHT_END_HOUR   = 6;    /* ... até as 05:59 fica mais escuro */

/* Duração total de uma virada (as duas fases), em milissegundos. */
static const uint32_t FLIP_TIME_MS  = 600;
/* Atraso entre dígitos vizinhos que viram juntos (efeito cascata). */
static const uint32_t FLIP_STAGGER_MS = 90;

/*============================================================================
 * 2) GEOMETRIA DA TELA E DOS CARTÕES (paisagem: 240 x 135)
 *==========================================================================*/
#define SCR_W        240              /* Largura útil em paisagem           */
#define SCR_H        135              /* Altura útil em paisagem            */

#define CARD_W        50              /* Largura de cada cartão (dígito)    */
#define CARD_H        92              /* Altura total do cartão             */
#define HALF_H        45              /* Altura de cada metade do cartão    */
#define HINGE_GAP      2              /* Fenda escura da "dobradiça"        */
#define BOT_Y   (HALF_H + HINGE_GAP)  /* Início da metade de baixo (47)     */
#define CARD_RADIUS    6              /* Raio dos cantos das metades        */
#define CARD_Y         6              /* Topo dos cartões na tela           */
#define PAIR_GAP       4              /* Espaço entre os dois dígitos de um par */
#define COLON_W       20              /* Largura da área dos dois-pontos    */

/* Linha (em coordenadas do cartão) onde o rótulo do dígito começa, para que o
 * algarismo (altura de linha 51 px da fonte de 66 px) fique centralizado. */
#define DIGIT_LINE_H  51
#define LABEL_Y       ((CARD_H - DIGIT_LINE_H) / 2)

/* Fator da ilusão de perspectiva: quanto o algarismo desliza em direção à
 * dobradiça enquanto a plaqueta "dobra" (0 = só recorta; 1 = acompanha a borda). */
#define FLIP_SLIDE_NUM 1
#define FLIP_SLIDE_DEN 2

/* Posição X de cada um dos quatro cartões: [H dezena][H unidade] : [M dez.][M un.] */
static const lv_coord_t CARD_X[4] = {
    6,                                            /* Dezena da hora   */
    6 + CARD_W + PAIR_GAP,                        /* Unidade da hora  */
    6 + 2 * CARD_W + PAIR_GAP + COLON_W,          /* Dezena do minuto */
    6 + 3 * CARD_W + 2 * PAIR_GAP + COLON_W       /* Unidade do minuto*/
};

/*============================================================================
 * 3) CORES
 *==========================================================================*/
#define COLOR_BG          lv_color_hex(0x000000)  /* Fundo da tela               */
#define COLOR_CARD_TOP    lv_color_hex(0x2E2E30)  /* Metade de cima (mais clara) */
#define COLOR_CARD_BOT    lv_color_hex(0x262628)  /* Metade de baixo             */
#define COLOR_FLAP_DARK   lv_color_hex(0x0A0A0A)  /* Cor da plaqueta "de lado"   */
#define COLOR_DIGIT       lv_color_hex(0xF4F4F4)  /* Algarismos                  */
#define COLOR_ACCENT      lv_color_hex(0xFFB000)  /* Dois-pontos, barra, Wi-Fi   */
#define COLOR_TEXT_DIM    lv_color_hex(0x9A9A9A)  /* Textos secundários          */
#define COLOR_ERROR       lv_color_hex(0xE04040)  /* Wi-Fi desconectado          */

/*============================================================================
 * 4) FONTES PRÓPRIAS (arquivos .c na pasta do sketch)
 *==========================================================================*/
LV_FONT_DECLARE(font_flip_66);   /* Algarismos 0-9, Inter Bold 66 px            */
LV_FONT_DECLARE(font_info_16);   /* ASCII + Latin-1 (acentos), Inter SemiBold 16 */

/*============================================================================
 * 5) OBJETOS GLOBAIS
 *==========================================================================*/

/* --- Tela (LovyanGFX) e driver de vídeo da LVGL --- */
static LGFX tft;                                   /* Tela configurada em LGFX_ST7789.hpp */
static lv_disp_draw_buf_t draw_buf;                /* Descritor do buffer de desenho      */
static lv_color_t draw_pixels[SCR_W * 30];         /* Buffer de 30 linhas (14,4 kB)       */
static lv_disp_drv_t disp_drv;                     /* Driver de vídeo da LVGL             */

/* --- Um cartão flip (um algarismo) ---
 * Cada cartão é feito de 4 metades sobrepostas:
 *   top_static : metade de cima fixa  -> mostra o dígito NOVO durante a virada
 *   bot_static : metade de baixo fixa -> mostra o dígito ANTIGO durante a virada
 *   top_flap   : plaqueta de cima que dobra (fase 1) -> dígito ANTIGO
 *   bot_flap   : plaqueta de baixo que desce (fase 2) -> dígito NOVO
 * Em repouso as plaquetas ficam ocultas e as duas metades fixas mostram o
 * mesmo algarismo. */
typedef struct {
    lv_obj_t *card;                 /* Contêiner do cartão                     */
    lv_obj_t *top_static, *top_static_lbl;
    lv_obj_t *bot_static, *bot_static_lbl;
    lv_obj_t *top_flap,   *top_flap_lbl;
    lv_obj_t *bot_flap,   *bot_flap_lbl;
    char      shown;                /* Algarismo atualmente exibido ('0'..'9') */
    char      target;               /* Algarismo pedido (pode chegar durante uma virada) */
    bool      animating;            /* true enquanto a animação estiver rodando */
    char      txt_old[2];           /* Texto do dígito antigo (buffer estático) */
    char      txt_new[2];           /* Texto do dígito novo   (buffer estático) */
} flip_card_t;

static flip_card_t cards[4];        /* HH:MM */

/* --- Demais elementos da interface --- */
static lv_obj_t *colon_dot_top;     /* Ponto de cima dos dois-pontos   */
static lv_obj_t *colon_dot_bot;     /* Ponto de baixo dos dois-pontos  */
static lv_obj_t *sec_bar;           /* Barra de progresso dos segundos */
static lv_obj_t *lbl_date;          /* Data (ou mensagem de estado)    */
static lv_obj_t *lbl_seconds;       /* Segundos e AM/PM                */
static lv_obj_t *lbl_wifi;          /* Ícone de Wi-Fi                  */

/* --- Estado da aplicação --- */
static bool    ntp_started   = false;   /* configTzTime() já foi chamado?   */
static bool    time_valid    = false;   /* Já recebemos a hora do NTP?      */
static int     last_second   = -1;      /* Para atualizar só quando muda    */
static int     last_bright_h = -1;      /* Hora em que o brilho foi ajustado */

/* Nomes em português para a data. */
static const char *DIAS[7]   = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
static const char *MESES[12] = {"Jan", "Fev", "Mar", "Abr", "Mai", "Jun",
                                "Jul", "Ago", "Set", "Out", "Nov", "Dez"};

/*============================================================================
 * 6) PONTE LVGL <-> LovyanGFX
 *==========================================================================*/

/* Copia para a tela o retângulo que a LVGL acabou de desenhar no buffer. */
static void disp_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    const uint32_t w = (uint32_t)(area->x2 - area->x1 + 1);
    const uint32_t h = (uint32_t)(area->y2 - area->y1 + 1);

    tft.startWrite();                                   /* Reserva o SPI          */
    tft.setAddrWindow(area->x1, area->y1, w, h);        /* Janela de escrita       */
    tft.writePixels((lgfx::rgb565_t *)&color_p->full, w * h); /* Envia os pixels   */
    tft.endWrite();                                     /* Libera o SPI           */

    lv_disp_flush_ready(drv);                           /* Avisa a LVGL: terminou */
}

/* Inicializa a tela física e registra o driver de vídeo na LVGL. */
static void display_init(void)
{
    tft.init();
    tft.setRotation(1);                 /* Paisagem: 240 x 135 com USB à direita (use 3 para girar 180°) */
    tft.setBrightness(BRIGHTNESS_DAY);
    tft.fillScreen(TFT_BLACK);

    lv_init();

    lv_disp_draw_buf_init(&draw_buf, draw_pixels, NULL, SCR_W * 30);

    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = SCR_W;
    disp_drv.ver_res  = SCR_H;
    disp_drv.flush_cb = disp_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
}

/*============================================================================
 * 7) CARTÕES FLIP
 *==========================================================================*/

/* Remove os estilos do tema e deixa o objeto "cru" (sem rolagem nem clique). */
static void plain_obj(lv_obj_t *o)
{
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
}

/* Cria uma metade de cartão (fundo arredondado + rótulo com o algarismo).
 * O rótulo tem a altura do cartão inteiro; a metade recorta o que sobra, então
 * a metade de cima mostra só a parte de cima do algarismo, e vice-versa. */
static lv_obj_t *make_half(lv_obj_t *parent, bool is_top, lv_color_t bg, lv_obj_t **lbl_out)
{
    lv_obj_t *half = lv_obj_create(parent);
    plain_obj(half);
    lv_obj_set_size(half, CARD_W, HALF_H);
    lv_obj_set_pos(half, 0, is_top ? 0 : BOT_Y);
    lv_obj_set_style_bg_color(half, bg, 0);
    lv_obj_set_style_bg_opa(half, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(half, CARD_RADIUS, 0);

    lv_obj_t *lbl = lv_label_create(half);
    plain_obj(lbl);
    lv_obj_set_width(lbl, CARD_W);
    lv_obj_set_style_text_font(lbl, &font_flip_66, 0);
    lv_obj_set_style_text_color(lbl, COLOR_DIGIT, 0);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    /* Posição do rótulo relativa à metade = posição no cartão - topo da metade */
    lv_obj_set_pos(lbl, 0, is_top ? LABEL_Y : LABEL_Y - BOT_Y);
    lv_label_set_text_static(lbl, "0");

    *lbl_out = lbl;
    return half;
}

/* Monta um cartão completo na posição X indicada. */
static void card_create(flip_card_t *c, lv_obj_t *parent, lv_coord_t x)
{
    c->card = lv_obj_create(parent);
    plain_obj(c->card);
    lv_obj_set_size(c->card, CARD_W, CARD_H);
    lv_obj_set_pos(c->card, x, CARD_Y);

    /* Ordem de criação = ordem de desenho: plaquetas por cima das metades fixas. */
    c->top_static = make_half(c->card, true,  COLOR_CARD_TOP, &c->top_static_lbl);
    c->bot_static = make_half(c->card, false, COLOR_CARD_BOT, &c->bot_static_lbl);
    c->top_flap   = make_half(c->card, true,  COLOR_CARD_TOP, &c->top_flap_lbl);
    c->bot_flap   = make_half(c->card, false, COLOR_CARD_BOT, &c->bot_flap_lbl);

    lv_obj_add_flag(c->top_flap, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(c->bot_flap, LV_OBJ_FLAG_HIDDEN);

    c->shown     = '0';
    c->target    = '0';
    c->animating = false;
    c->txt_old[0] = '0'; c->txt_old[1] = '\0';
    c->txt_new[0] = '0'; c->txt_new[1] = '\0';
}

/* Curvas de suavização (entrada em t de 0 a 1024, saída de 0 a 1024).
 * ease_in : começa devagar e acelera (a plaqueta "cai").
 * ease_out: chega rápido e freia no fim (a plaqueta "assenta"). */
static int32_t ease_in(int32_t t)  { return (t * t) >> 10; }
static int32_t ease_out(int32_t t) { int32_t u = 1024 - t; return 1024 - ((u * u) >> 10); }

/* Ajusta a plaqueta de CIMA para uma abertura h (HALF_H = aberta, 0 = fechada).
 * A plaqueta fica presa na dobradiça (borda de baixo fixa), encolhe para baixo,
 * o algarismo desliza em direção à dobradiça e a cor escurece. */
static void top_flap_set(flip_card_t *c, int32_t h)
{
    const int32_t closed = HALF_H - h;                       /* Quanto já fechou (px) */
    lv_obj_set_height(c->top_flap, h);
    lv_obj_set_y(c->top_flap, HALF_H - h);
    /* Posição do algarismo no cartão: parte da original + deslize parcial. */
    const int32_t lbl_card_y = LABEL_Y + (closed * FLIP_SLIDE_NUM) / FLIP_SLIDE_DEN;
    lv_obj_set_y(c->top_flap_lbl, lbl_card_y - (HALF_H - h));
    /* Sombreamento: quanto mais fechada, mais escura (mix 255 = cor original). */
    const uint8_t mix = (uint8_t)(80 + (175 * h) / HALF_H);
    lv_obj_set_style_bg_color(c->top_flap, lv_color_mix(COLOR_CARD_TOP, COLOR_FLAP_DARK, mix), 0);
    lv_obj_set_style_text_opa(c->top_flap_lbl, (lv_opa_t)(110 + (145 * h) / HALF_H), 0);
}

/* Ajusta a plaqueta de BAIXO para uma abertura h (0 = recolhida, HALF_H = assentada).
 * A plaqueta cresce a partir da dobradiça (borda de cima fixa); o algarismo vem
 * de perto da dobradiça até a posição normal e a cor clareia. */
static void bot_flap_set(flip_card_t *c, int32_t h)
{
    const int32_t missing = HALF_H - h;                      /* Quanto falta abrir (px) */
    lv_obj_set_height(c->bot_flap, h);
    lv_obj_set_y(c->bot_flap, BOT_Y);
    const int32_t lbl_card_y = LABEL_Y - (missing * FLIP_SLIDE_NUM) / FLIP_SLIDE_DEN;
    lv_obj_set_y(c->bot_flap_lbl, lbl_card_y - BOT_Y);
    const uint8_t mix = (uint8_t)(80 + (175 * h) / HALF_H);
    lv_obj_set_style_bg_color(c->bot_flap, lv_color_mix(COLOR_CARD_BOT, COLOR_FLAP_DARK, mix), 0);
    lv_obj_set_style_text_opa(c->bot_flap_lbl, (lv_opa_t)(110 + (145 * h) / HALF_H), 0);
}

/* Chamada pela LVGL a cada quadro da animação: v vai de 0 a 2048.
 *   0..1023    -> fase 1 (plaqueta de cima dobrando)
 *   1024..2048 -> fase 2 (plaqueta de baixo descendo) */
static void flip_anim_exec_cb(void *var, int32_t v)
{
    flip_card_t *c = (flip_card_t *)var;

    if (v < 1024) {
        const int32_t p = ease_in(v);                         /* 0..1024 */
        top_flap_set(c, HALF_H - (HALF_H * p) / 1024);
        lv_obj_clear_flag(c->top_flap, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(c->bot_flap, LV_OBJ_FLAG_HIDDEN);
    } else {
        const int32_t p = ease_out(v - 1024);                 /* 0..1024 */
        lv_obj_add_flag(c->top_flap, LV_OBJ_FLAG_HIDDEN);
        bot_flap_set(c, (HALF_H * p) / 1024);
        lv_obj_clear_flag(c->bot_flap, LV_OBJ_FLAG_HIDDEN);
    }
}

static void card_flip_start(flip_card_t *c, char to, uint32_t delay_ms);

/* Fim da virada: o cartão volta ao repouso mostrando o dígito novo. Se outro
 * dígito foi pedido durante a animação, começa uma nova virada em seguida. */
static void flip_anim_ready_cb(lv_anim_t *a)
{
    flip_card_t *c = (flip_card_t *)a->var;

    c->txt_old[0] = c->txt_new[0];
    lv_label_set_text_static(c->bot_static_lbl, c->txt_new);
    lv_label_set_text_static(c->top_static_lbl, c->txt_new);
    lv_obj_add_flag(c->top_flap, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(c->bot_flap, LV_OBJ_FLAG_HIDDEN);

    c->animating = false;
    if (c->target != c->shown) {
        card_flip_start(c, c->target, 0);
    }
}

/* Inicia a virada de um cartão até o algarismo "to", após "delay_ms". */
static void card_flip_start(flip_card_t *c, char to, uint32_t delay_ms)
{
    c->target = to;
    if (c->animating || to == c->shown) return;   /* Já virando, ou nada a fazer */

    c->animating  = true;
    c->txt_old[0] = c->shown;
    c->txt_new[0] = to;
    c->shown      = to;

    /* Monta a cena inicial da virada:
     *   metade fixa de cima  -> novo (fica escondida atrás da plaqueta de cima)
     *   metade fixa de baixo -> antigo (até a plaqueta de baixo cobri-la)
     *   plaqueta de cima     -> antigo, aberta
     *   plaqueta de baixo    -> novo, recolhida e oculta */
    lv_label_set_text_static(c->top_static_lbl, c->txt_new);
    lv_label_set_text_static(c->bot_static_lbl, c->txt_old);
    lv_label_set_text_static(c->top_flap_lbl,   c->txt_old);
    lv_label_set_text_static(c->bot_flap_lbl,   c->txt_new);
    top_flap_set(c, HALF_H);
    bot_flap_set(c, 0);
    lv_obj_clear_flag(c->top_flap, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(c->bot_flap, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, c);
    lv_anim_set_exec_cb(&a, flip_anim_exec_cb);
    lv_anim_set_values(&a, 0, 2048);
    lv_anim_set_time(&a, FLIP_TIME_MS);
    lv_anim_set_delay(&a, delay_ms);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);   /* A suavização é feita no exec_cb */
    lv_anim_set_ready_cb(&a, flip_anim_ready_cb);
    lv_anim_start(&a);
}

/* Mostra um algarismo imediatamente, sem animação (usado na primeira exibição). */
static void card_set_instant(flip_card_t *c, char d)
{
    if (c->animating) return;
    c->shown = c->target = d;
    c->txt_old[0] = c->txt_new[0] = d;
    lv_label_set_text_static(c->top_static_lbl, c->txt_new);
    lv_label_set_text_static(c->bot_static_lbl, c->txt_new);
}

/*============================================================================
 * 8) INTERFACE (montagem da tela)
 *==========================================================================*/

/* Cria um ponto dos dois-pontos. */
static lv_obj_t *make_colon_dot(lv_obj_t *parent, lv_coord_t y)
{
    lv_obj_t *d = lv_obj_create(parent);
    plain_obj(d);
    lv_obj_set_size(d, 8, 8);
    lv_obj_set_pos(d, CARD_X[1] + CARD_W + (COLON_W - 8) / 2, y);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(d, COLOR_ACCENT, 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    return d;
}

/* Cria um rótulo de texto pequeno da linha de informações. */
static lv_obj_t *make_info_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

/* Monta todos os elementos da tela. */
static void ui_create(void)
{
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* Quatro cartões HH:MM */
    for (int i = 0; i < 4; i++) {
        card_create(&cards[i], scr, CARD_X[i]);
    }

    /* Dois-pontos entre horas e minutos */
    colon_dot_top = make_colon_dot(scr, CARD_Y + CARD_H / 2 - 18);
    colon_dot_bot = make_colon_dot(scr, CARD_Y + CARD_H / 2 + 10);

    /* Barra fina de segundos logo abaixo dos cartões */
    sec_bar = lv_bar_create(scr);
    lv_obj_remove_style_all(sec_bar);
    lv_obj_set_size(sec_bar, CARD_X[3] + CARD_W - CARD_X[0], 3);
    lv_obj_set_pos(sec_bar, CARD_X[0], CARD_Y + CARD_H + 4);
    lv_obj_set_style_bg_color(sec_bar, lv_color_hex(0x1C1C1C), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sec_bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sec_bar, COLOR_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(sec_bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(sec_bar, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(sec_bar, 2, LV_PART_INDICATOR);
    lv_bar_set_range(sec_bar, 0, 59);
    lv_bar_set_value(sec_bar, 0, LV_ANIM_OFF);

    /* Linha de informações: data à esquerda, segundos e Wi-Fi à direita */
    const lv_coord_t info_y = CARD_Y + CARD_H + 12;

    lbl_date = make_info_label(scr, &font_info_16, COLOR_TEXT_DIM);
    lv_obj_set_pos(lbl_date, CARD_X[0] + 2, info_y);
    lv_label_set_text(lbl_date, "Iniciando...");

    lbl_wifi = make_info_label(scr, &lv_font_montserrat_14, COLOR_ERROR);
    lv_obj_align(lbl_wifi, LV_ALIGN_TOP_RIGHT, -(SCR_W - (CARD_X[3] + CARD_W)) - 2, info_y + 1);
    lv_label_set_text_static(lbl_wifi, LV_SYMBOL_WIFI);

    lbl_seconds = make_info_label(scr, &font_info_16, COLOR_DIGIT);
    lv_obj_align_to(lbl_seconds, lbl_wifi, LV_ALIGN_OUT_LEFT_MID, -8, -1);
    lv_label_set_text(lbl_seconds, "");
}

/*============================================================================
 * 9) WI-FI E NTP
 *==========================================================================*/

/* Inicia a conexão Wi-Fi sem bloquear (o progresso é acompanhado por timer). */
static void wifi_start(void)
{
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);          /* Não grava as credenciais na flash a cada boot */
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.printf("[WiFi] Conectando a \"%s\"...\n", WIFI_SSID);
}

/* Timer de 1 s: acompanha o Wi-Fi, inicia o NTP na primeira conexão e
 * atualiza o ícone. Se cair, pede reconexão a cada 10 s. */
static void wifi_watch_timer_cb(lv_timer_t *t)
{
    (void)t;
    static uint32_t last_retry_ms = 0;
    const bool connected = (WiFi.status() == WL_CONNECTED);

    lv_obj_set_style_text_color(lbl_wifi, connected ? COLOR_ACCENT : COLOR_ERROR, 0);

    if (connected && !ntp_started) {
        /* Primeira conexão: configura fuso e servidores. O SNTP do ESP-IDF
         * continua ressincronizando sozinho (por padrão, a cada hora). */
        configTzTime(TIMEZONE, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
        ntp_started = true;
        Serial.printf("[WiFi] Conectado, IP %s. Iniciando NTP.\n",
                      WiFi.localIP().toString().c_str());
    }

    if (!connected && millis() - last_retry_ms > 10000) {
        last_retry_ms = millis();
        if (ntp_started) WiFi.reconnect();   /* Já conectou antes: só reconecta */
        Serial.println("[WiFi] Sem conexão; tentando novamente.");
    }

    if (!time_valid) {
        lv_label_set_text(lbl_date, connected ? "Sincronizando hora..." : "Conectando ao Wi-Fi...");
    }
}

/*============================================================================
 * 10) RELÓGIO
 *==========================================================================*/

/* Ajusta o brilho conforme o horário (modo noturno). Só age quando a hora muda. */
static void update_brightness(int hour)
{
    if (hour == last_bright_h) return;
    last_bright_h = hour;
    const bool night = (NIGHT_START_HOUR > NIGHT_END_HOUR)
                           ? (hour >= NIGHT_START_HOUR || hour < NIGHT_END_HOUR)
                           : (hour >= NIGHT_START_HOUR && hour < NIGHT_END_HOUR);
    tft.setBrightness(night ? BRIGHTNESS_NIGHT : BRIGHTNESS_DAY);
}

/* Timer de 100 ms: lê a hora local e atualiza a tela quando o segundo muda. */
static void clock_timer_cb(lv_timer_t *t)
{
    (void)t;
    const time_t now = time(nullptr);
    if (now < 1700000000) return;            /* Ainda sem hora válida do NTP (antes de 2023) */

    struct tm tm_now;
    localtime_r(&now, &tm_now);
    if (tm_now.tm_sec == last_second) return;
    last_second = tm_now.tm_sec;

    /* Hora no formato escolhido */
    int hour = tm_now.tm_hour;
    if (!USE_24H) {
        hour = hour % 12;
        if (hour == 0) hour = 12;
    }
    const char digits[4] = {
        (char)('0' + hour / 10),            (char)('0' + hour % 10),
        (char)('0' + tm_now.tm_min / 10),   (char)('0' + tm_now.tm_min % 10)
    };

    if (!time_valid) {
        /* Primeira hora válida: mostra direto, sem animar a partir de 00:00. */
        time_valid = true;
        for (int i = 0; i < 4; i++) card_set_instant(&cards[i], digits[i]);
        Serial.printf("[NTP] Hora sincronizada: %02d:%02d:%02d\n",
                      tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec);
    } else {
        /* Vira, da direita para a esquerda, só os dígitos que mudaram. */
        uint32_t delay_ms = 0;
        for (int i = 3; i >= 0; i--) {
            if (cards[i].target != digits[i]) {
                card_flip_start(&cards[i], digits[i], delay_ms);
                delay_ms += FLIP_STAGGER_MS;
            }
        }
    }

    /* Dois-pontos piscando: acesos nos segundos pares */
    const lv_opa_t colon_opa = (tm_now.tm_sec % 2 == 0) ? LV_OPA_COVER : LV_OPA_30;
    lv_obj_set_style_bg_opa(colon_dot_top, colon_opa, 0);
    lv_obj_set_style_bg_opa(colon_dot_bot, colon_opa, 0);

    /* Barra e texto dos segundos (com AM/PM no modo 12 h) */
    lv_bar_set_value(sec_bar, tm_now.tm_sec, LV_ANIM_OFF);
    if (USE_24H) {
        lv_label_set_text_fmt(lbl_seconds, ":%02d", tm_now.tm_sec);
    } else {
        lv_label_set_text_fmt(lbl_seconds, "%s :%02d", tm_now.tm_hour < 12 ? "AM" : "PM", tm_now.tm_sec);
    }
    lv_obj_align_to(lbl_seconds, lbl_wifi, LV_ALIGN_OUT_LEFT_MID, -8, -1);

    /* Data em português, ex.: "Qui, 17 Dez 2026" */
    lv_label_set_text_fmt(lbl_date, "%s, %02d %s %04d",
                          DIAS[tm_now.tm_wday], tm_now.tm_mday,
                          MESES[tm_now.tm_mon], tm_now.tm_year + 1900);

    update_brightness(tm_now.tm_hour);
}

/*============================================================================
 * 11) SETUP E LOOP DO ARDUINO
 *==========================================================================*/

void setup(void)
{
    Serial.begin(115200);
    delay(200);                               /* Dá tempo ao USB CDC de enumerar */
    Serial.println();
    Serial.println("=== Flip Clock ESP32-S3 ===");

    /* Aplica o fuso já no boot, para localtime() funcionar desde o início. */
    setenv("TZ", TIMEZONE, 1);
    tzset();

    display_init();                           /* Tela + LVGL */
    ui_create();                              /* Cartões, barra e textos */
    wifi_start();                             /* Conexão em segundo plano */

    lv_timer_create(clock_timer_cb, 100, NULL);       /* Relógio: 10x por segundo */
    lv_timer_create(wifi_watch_timer_cb, 1000, NULL); /* Wi-Fi/NTP: 1x por segundo */
    wifi_watch_timer_cb(NULL);                        /* Primeira atualização imediata */
}

void loop(void)
{
    lv_timer_handler();                       /* Desenha, anima e roda os timers da LVGL */
    delay(2);                                 /* Cede tempo às tarefas do Wi-Fi */
}
