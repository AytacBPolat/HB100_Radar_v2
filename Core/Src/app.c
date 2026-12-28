#include "app.h"
#include <stdio.h>

/* ================= LCD 1602A (4 bit) ================= */
/* RS=PB4(D5)  E=PB5(D4)  D4=PB10(D6)  D5=PA8(D7)  D6=PA9(D8)  D7=PC7(D9) */

static void pinYaz(GPIO_TypeDef *port, uint16_t pin, uint8_t deger)
{
    HAL_GPIO_WritePin(port, pin, deger ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void nibbleGonder(uint8_t n)
{
    pinYaz(GPIOB, GPIO_PIN_10, n & 0x01);
    pinYaz(GPIOA, GPIO_PIN_8,  n & 0x02);
    pinYaz(GPIOA, GPIO_PIN_9,  n & 0x04);
    pinYaz(GPIOC, GPIO_PIN_7,  n & 0x08);

    pinYaz(GPIOB, GPIO_PIN_5, 1);   /* E darbesi */
    HAL_Delay(1);
    pinYaz(GPIOB, GPIO_PIN_5, 0);
    HAL_Delay(1);
}

static void byteGonder(uint8_t b, uint8_t rs)
{
    pinYaz(GPIOB, GPIO_PIN_4, rs);
    nibbleGonder(b >> 4);
    nibbleGonder(b & 0x0F);
}

static void LCD_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;

    g.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    HAL_GPIO_Init(GPIOA, &g);
    g.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_10;
    HAL_GPIO_Init(GPIOB, &g);
    g.Pin = GPIO_PIN_7;
    HAL_GPIO_Init(GPIOC, &g);

    pinYaz(GPIOB, GPIO_PIN_4, 0);
    pinYaz(GPIOB, GPIO_PIN_5, 0);
    HAL_Delay(50);

    /* 4 bit moda gecis */
    nibbleGonder(0x03); HAL_Delay(5);
    nibbleGonder(0x03); HAL_Delay(1);
    nibbleGonder(0x03);
    nibbleGonder(0x02);

    byteGonder(0x28, 0);   /* 4 bit, 2 satir */
    byteGonder(0x0C, 0);   /* ekran acik, imlec kapali */
    byteGonder(0x06, 0);   /* imlec saga */
    byteGonder(0x01, 0);   /* ekrani temizle */
    HAL_Delay(2);
}

static void LCD_SetCursor(uint8_t satir, uint8_t sutun)
{
    byteGonder((satir ? 0xC0 : 0x80) + sutun, 0);
}

static void LCD_Print(const char *yazi)
{
    while (*yazi) byteGonder((uint8_t)*yazi++, 1);
}

/* ================= Hiz olcumu ================= */
extern ADC_HandleTypeDef hadc;
extern TIM_HandleTypeDef htim3;

#define FS          10000UL   /* ornekleme frekansi (Hz) */
#define N           1024      /* bir olcum penceresi: 102 ms */
#define ESIK_PP     200       /* bundan kucuk sinyal gurultu sayilir */

static uint16_t tampon[2 * N];
static  const uint16_t *volatile hazir = 0;

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *h) { hazir = &tampon[0]; }
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *h)     { hazir = &tampon[N]; }

/* Frekansi Hz x 10 olarak dondurur, pp: tepeden tepeye genlik */
static uint32_t frekansBul(const volatile uint16_t *v, uint32_t *pp)
{
    uint32_t toplam = 0, min = 4095, max = 0;
    int i, ilk = -1, son = -1, adet = 0, altta = 0;

    for (i = 0; i < N; i++) {
        uint32_t x = v[i];
        toplam += x;
        if (x < min) min = x;
        if (x > max) max = x;
    }
    *pp = max - min;
    if (*pp < ESIK_PP) return 0;

    int orta = toplam / N;
    int hist = *pp / 4;          /* histerezis */

    for (i = 0; i < N; i++) {
        if (v[i] < orta - hist) {
            altta = 1;
        } else if (altta && v[i] > orta + hist) {
            altta = 0;           /* yukselen gecis */
            if (ilk < 0) ilk = i;
            son = i;
            adet++;
        }
    }
    if (adet < 2) return 0;
    return (uint32_t)(adet - 1) * FS * 10 / (son - ilk);
}

static void Hiz_Init(void)
{
    HAL_ADCEx_Calibration_Start(&hadc);
    HAL_ADC_Start_DMA(&hadc, (uint32_t *)tampon, 2 * N);
    HAL_TIM_Base_Start(&htim3);
}

static void Hiz_Gorev(void)
{
    static uint32_t sonYazma = 0;
    char satir[24], metin[24];
    uint32_t f10, v10, pp;

    if (hazir == 0) return;
    f10 = frekansBul(hazir, &pp);
    hazir = 0;

    if (HAL_GetTick() - sonYazma < 300) return;
    sonYazma = HAL_GetTick();

    v10 = f10 * 100 / 1949;      /* km/h x 10 */

    snprintf(metin, sizeof metin, "Hiz:%lu.%lu km/h",
             (unsigned long)(v10 / 10), (unsigned long)(v10 % 10));
    snprintf(satir, sizeof satir, "%-16s", metin);
    LCD_SetCursor(0, 0);
    LCD_Print(satir);

    snprintf(metin, sizeof metin, "Frekans:%lu Hz",
             (unsigned long)(f10 / 10));
    snprintf(satir, sizeof satir, "%-16s", metin);
    LCD_SetCursor(1, 0);
    LCD_Print(satir);

    hazir = 0;                   /* LCD yazarken eskiyen veriyi atla */
}

/* ================= Uygulama ================= */
void App_Init(void)
{
    LCD_Init();
    LCD_SetCursor(0, 0);
    LCD_Print("HB100 Hiz Olcer");
    Hiz_Init();
}

void App_Run(void)
{
    Hiz_Gorev();
}