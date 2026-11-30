/**
  ******************************************************************************
  * @file    ssd1306.h
  * @brief   Biblioteca I2C para display OLED SSD1306 (128x64 ou 128x32)
  *          usando STM32 HAL (NUCLEO-F401RE / STM32F4xx).
  *
  * @note    Conexao padrao na NUCLEO-F401RE (I2C1 da Aula15):
  *            VCC -> 3.3V
  *            GND -> GND
  *            SCL -> PB8 (pino D15 do conector Arduino)
  *            SDA -> PB9 (pino D14 do conector Arduino)
  ******************************************************************************
  */

#ifndef __SSD1306_H
#define __SSD1306_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* --------------------------------------------------------------------------
 * Configuracoes padrao (podem ser sobrescritas antes de incluir ssd1306.h)
 * -------------------------------------------------------------------------- */
#ifndef SSD1306_WIDTH
#define SSD1306_WIDTH        128U
#endif

#ifndef SSD1306_HEIGHT
#define SSD1306_HEIGHT       64U   /* 64 para OLED 0.96" (128x64) ou 32 para 0.91" (128x32) */
#endif

/* Endereco I2C em formato 8 bits da HAL (endereco 7 bits deslocado << 1) */
#ifndef SSD1306_I2C_ADDR
#define SSD1306_I2C_ADDR     (0x3CU << 1) /* 0x78 (padrao da maioria dos modulos) */
#endif

#define SSD1306_I2C_ADDR_ALT (0x3DU << 1) /* 0x7A (endereco alternativo) */

#ifndef SSD1306_I2C_TIMEOUT
#define SSD1306_I2C_TIMEOUT  100U         /* Timeout de transacao I2C em ms */
#endif

/* Offset horizontal: 0 para SSD1306; mude para 2 caso seu modulo 1.3" use controlador SH1106 */
#ifndef SSD1306_X_OFFSET
#define SSD1306_X_OFFSET     0U
#endif

#define SSD1306_BUFFER_SIZE  (SSD1306_WIDTH * SSD1306_HEIGHT / 8U)

/* --------------------------------------------------------------------------
 * Tipos
 * -------------------------------------------------------------------------- */
typedef enum {
    SSD1306_COLOR_BLACK = 0x00, /* Pixel apagado */
    SSD1306_COLOR_WHITE = 0x01  /* Pixel aceso   */
} SSD1306_Color_t;

typedef struct {
    I2C_HandleTypeDef *hi2c;             /* Ponteiro para o handle I2C (ex.: &hi2c1) */
    uint8_t address;                     /* Endereco I2C 8-bit (ex.: 0x3C << 1) */
    uint16_t cursor_x;                   /* Posicao X atual para escrita de texto */
    uint16_t cursor_y;                   /* Posicao Y atual para escrita de texto */
    uint8_t initialized;                 /* 1 = inicializado com sucesso */
    uint8_t buffer[SSD1306_BUFFER_SIZE]; /* Framebuffer local em RAM (1024 B p/ 128x64) */
} SSD1306_t;

/* --------------------------------------------------------------------------
 * Funcoes de controle e comunicacao I2C
 * -------------------------------------------------------------------------- */

/**
 * @brief  Procura o display nos enderecos padrao (0x3C e 0x3D).
 * @param  hi2c Ponteiro para o handle I2C.
 * @retval Endereco 8-bit encontrado (0x78 ou 0x7A), ou 0 se nao responder.
 */
uint8_t SSD1306_DetectAddress(I2C_HandleTypeDef *hi2c);

/**
 * @brief  Inicializa o display OLED SSD1306 via I2C e limpa a tela.
 * @param  dev     Ponteiro para a estrutura do display (alocar global/static!).
 * @param  hi2c    Ponteiro para o handle I2C (ex.: &hi2c1).
 * @param  address Endereco I2C 8-bit (ex.: SSD1306_I2C_ADDR). Se 0, usa o padrao.
 * @retval HAL_OK se o display respondeu e inicializou; caso contrario erro HAL.
 */
HAL_StatusTypeDef SSD1306_Init(SSD1306_t *dev, I2C_HandleTypeDef *hi2c, uint8_t address);

/**
 * @brief  Envia todo o framebuffer da RAM para a tela OLED via I2C.
 * @param  dev Ponteiro para a estrutura do display.
 * @retval HAL_StatusTypeDef.
 */
HAL_StatusTypeDef SSD1306_UpdateScreen(SSD1306_t *dev);

/**
 * @brief  Liga (on=1) ou desliga/sleep (on=0) o painel OLED.
 */
HAL_StatusTypeDef SSD1306_SetDisplayOn(SSD1306_t *dev, uint8_t on);

/**
 * @brief  Ajusta o contraste/brilho do display (0x00 a 0xFF).
 */
HAL_StatusTypeDef SSD1306_SetContrast(SSD1306_t *dev, uint8_t contrast);

/**
 * @brief  Inverte as cores da tela inteira por hardware (invert=1: fundo aceso).
 */
HAL_StatusTypeDef SSD1306_InvertDisplay(SSD1306_t *dev, uint8_t invert);

/* --------------------------------------------------------------------------
 * Funcoes de desenho no framebuffer (chame SSD1306_UpdateScreen para exibir)
 * -------------------------------------------------------------------------- */

void SSD1306_Fill(SSD1306_t *dev, SSD1306_Color_t color);
void SSD1306_Clear(SSD1306_t *dev);
void SSD1306_DrawPixel(SSD1306_t *dev, uint16_t x, uint16_t y, SSD1306_Color_t color);
void SSD1306_DrawHLine(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t w, SSD1306_Color_t color);
void SSD1306_DrawVLine(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t h, SSD1306_Color_t color);
void SSD1306_DrawLine(SSD1306_t *dev, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, SSD1306_Color_t color);
void SSD1306_DrawRect(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_Color_t color);
void SSD1306_FillRect(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_Color_t color);
void SSD1306_DrawCircle(SSD1306_t *dev, uint16_t x0, uint16_t y0, uint16_t r, SSD1306_Color_t color);
void SSD1306_DrawBitmap(SSD1306_t *dev, uint16_t x, uint16_t y,
                        const uint8_t *bitmap, uint16_t w, uint16_t h,
                        SSD1306_Color_t color);

/* --------------------------------------------------------------------------
 * Funcoes de texto (fonte 5x7 com escala 1, 2, 3...)
 * -------------------------------------------------------------------------- */

void SSD1306_SetCursor(SSD1306_t *dev, uint16_t x, uint16_t y);
char SSD1306_WriteChar(SSD1306_t *dev, char ch, uint8_t scale, SSD1306_Color_t color);
char SSD1306_WriteString(SSD1306_t *dev, const char *str, uint8_t scale, SSD1306_Color_t color);

#ifdef __cplusplus
}
#endif

#endif /* __SSD1306_H */

