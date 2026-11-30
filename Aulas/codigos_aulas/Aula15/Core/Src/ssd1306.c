/**
  ******************************************************************************
  * @file    ssd1306.c
  * @brief   Implementacao da biblioteca I2C para display OLED SSD1306
  *          usando STM32 HAL (compativel com bare-metal e FreeRTOS).
  ******************************************************************************
  */

#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <string.h>

/* Bytes de controle do protocolo I2C do SSD1306 */
#define SSD1306_CTRL_CMD   0x00U  /* Co=0, D/C#=0 -> sequencia de comandos */
#define SSD1306_CTRL_DATA  0x40U  /* Co=0, D/C#=1 -> sequencia de dados GDDRAM */

/* --------------------------------------------------------------------------
 * Funcoes auxiliares privadas (I2C)
 * -------------------------------------------------------------------------- */

static HAL_StatusTypeDef ssd1306_write_cmd(SSD1306_t *dev, uint8_t cmd)
{
    return HAL_I2C_Mem_Write(dev->hi2c,
                             dev->address,
                             SSD1306_CTRL_CMD,
                             I2C_MEMADD_SIZE_8BIT,
                             &cmd,
                             1U,
                             SSD1306_I2C_TIMEOUT);
}

static HAL_StatusTypeDef ssd1306_write_cmd_list(SSD1306_t *dev, const uint8_t *cmds, uint16_t len)
{
    return HAL_I2C_Mem_Write(dev->hi2c,
                             dev->address,
                             SSD1306_CTRL_CMD,
                             I2C_MEMADD_SIZE_8BIT,
                             (uint8_t *)cmds,
                             len,
                             SSD1306_I2C_TIMEOUT);
}

/* --------------------------------------------------------------------------
 * Controle e comunicacao I2C
 * -------------------------------------------------------------------------- */

uint8_t SSD1306_DetectAddress(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == NULL) {
        return 0U;
    }

    if (HAL_I2C_IsDeviceReady(hi2c, SSD1306_I2C_ADDR, 2U, SSD1306_I2C_TIMEOUT) == HAL_OK) {
        return SSD1306_I2C_ADDR;
    }
    if (HAL_I2C_IsDeviceReady(hi2c, SSD1306_I2C_ADDR_ALT, 2U, SSD1306_I2C_TIMEOUT) == HAL_OK) {
        return SSD1306_I2C_ADDR_ALT;
    }

    return 0U;
}

HAL_StatusTypeDef SSD1306_Init(SSD1306_t *dev, I2C_HandleTypeDef *hi2c, uint8_t address)
{
    if (dev == NULL || hi2c == NULL) {
        return HAL_ERROR;
    }

    dev->hi2c        = hi2c;
    dev->address     = (address != 0U) ? address : SSD1306_I2C_ADDR;
    dev->cursor_x    = 0U;
    dev->cursor_y    = 0U;
    dev->initialized = 0U;

    /* Pequeno atraso para estabilizacao da alimentacao do OLED */
    HAL_Delay(100U);

    /* Verifica se o OLED responde no barramento I2C */
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(dev->hi2c, dev->address, 3U, SSD1306_I2C_TIMEOUT);
    if (status != HAL_OK) {
        return status;
    }

    /* Sequencia oficial de inicializacao do controlador SSD1306 */
    static const uint8_t init_cmds[] = {
        0xAEU,                               /* Display OFF */
        0x20U, 0x02U,                        /* Modo de enderecamento por pagina (Page Addressing) */
        0xB0U,                               /* Pagina inicial = 0 */
        0xC8U,                               /* Direcao de varredura COM remapeada (topo -> base) */
        0x00U,                               /* Coluna inicial (nibble baixo) */
        0x10U,                               /* Coluna inicial (nibble alto) */
        0x40U,                               /* Linha inicial de exibicao = 0 */
        0x81U, 0xCFU,                        /* Contraste (0x00..0xFF) */
        0xA1U,                               /* Segment re-map: coluna 127 -> SEG0 (esq -> dir) */
        0xA6U,                               /* Display normal (nao invertido) */
        0xA8U, (uint8_t)(SSD1306_HEIGHT - 1U), /* Multiplex ratio (0x3F p/ 64px, 0x1F p/ 32px) */
        0xA4U,                               /* Saida segue conteudo da GDDRAM */
        0xD3U, 0x00U,                        /* Display offset = 0 */
        0xD5U, 0x80U,                        /* Clock divide ratio / frequencia do oscilador */
        0xD9U, 0xF1U,                        /* Pre-charge period (charge pump interno) */
#if (SSD1306_HEIGHT == 32U)
        0xDAU, 0x02U,                        /* Configuracao dos pinos COM para 128x32 */
#else
        0xDAU, 0x12U,                        /* Configuracao dos pinos COM para 128x64 */
#endif
        0xDBU, 0x20U,                        /* Nivel VCOMH deselect (0.77 * Vcc) */
        0x8DU, 0x14U,                        /* Habilita Charge Pump interno */
        0x2EU,                               /* Desativa scroll caso estivesse ativo antes do reset */
        0xAFU                                /* Display ON */
    };

    status = ssd1306_write_cmd_list(dev, init_cmds, (uint16_t)sizeof(init_cmds));
    if (status != HAL_OK) {
        return status;
    }

    dev->initialized = 1U;

    /* Limpa o lixo aleatorio da memoria GDDRAM ao ligar */
    SSD1306_Clear(dev);
    return SSD1306_UpdateScreen(dev);
}

HAL_StatusTypeDef SSD1306_UpdateScreen(SSD1306_t *dev)
{
    if (dev == NULL || !dev->initialized) {
        return HAL_ERROR;
    }

    const uint8_t pages = (uint8_t)(SSD1306_HEIGHT / 8U);

    for (uint8_t page = 0U; page < pages; page++) {
        uint8_t cmds[3] = {
            (uint8_t)(0xB0U + page),
            (uint8_t)(0x00U + (SSD1306_X_OFFSET & 0x0FU)),
            (uint8_t)(0x10U + ((SSD1306_X_OFFSET >> 4U) & 0x0FU))
        };

        HAL_StatusTypeDef status = ssd1306_write_cmd_list(dev, cmds, 3U);
        if (status != HAL_OK) {
            return status;
        }

        status = HAL_I2C_Mem_Write(dev->hi2c,
                                   dev->address,
                                   SSD1306_CTRL_DATA,
                                   I2C_MEMADD_SIZE_8BIT,
                                   &dev->buffer[page * SSD1306_WIDTH],
                                   SSD1306_WIDTH,
                                   SSD1306_I2C_TIMEOUT);
        if (status != HAL_OK) {
            return status;
        }
    }

    return HAL_OK;
}

HAL_StatusTypeDef SSD1306_SetDisplayOn(SSD1306_t *dev, uint8_t on)
{
    if (dev == NULL || !dev->initialized) {
        return HAL_ERROR;
    }
    return ssd1306_write_cmd(dev, on ? 0xAFU : 0xAEU);
}

HAL_StatusTypeDef SSD1306_SetContrast(SSD1306_t *dev, uint8_t contrast)
{
    if (dev == NULL || !dev->initialized) {
        return HAL_ERROR;
    }
    uint8_t cmds[2] = { 0x81U, contrast };
    return ssd1306_write_cmd_list(dev, cmds, 2U);
}

HAL_StatusTypeDef SSD1306_InvertDisplay(SSD1306_t *dev, uint8_t invert)
{
    if (dev == NULL || !dev->initialized) {
        return HAL_ERROR;
    }
    return ssd1306_write_cmd(dev, invert ? 0xA7U : 0xA6U);
}

/* --------------------------------------------------------------------------
 * Primitivas de desenho no framebuffer
 * -------------------------------------------------------------------------- */

void SSD1306_Fill(SSD1306_t *dev, SSD1306_Color_t color)
{
    if (dev == NULL) {
        return;
    }
    memset(dev->buffer, (color == SSD1306_COLOR_WHITE) ? 0xFF : 0x00, sizeof(dev->buffer));
}

void SSD1306_Clear(SSD1306_t *dev)
{
    if (dev == NULL) {
        return;
    }
    SSD1306_Fill(dev, SSD1306_COLOR_BLACK);
    dev->cursor_x = 0U;
    dev->cursor_y = 0U;
}

void SSD1306_DrawPixel(SSD1306_t *dev, uint16_t x, uint16_t y, SSD1306_Color_t color)
{
    if (dev == NULL || x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) {
        return;
    }

    uint16_t index = x + (y / 8U) * SSD1306_WIDTH;
    uint8_t  mask  = (uint8_t)(1U << (y & 7U));

    if (color == SSD1306_COLOR_WHITE) {
        dev->buffer[index] |= mask;
    } else {
        dev->buffer[index] &= (uint8_t)(~mask);
    }
}

void SSD1306_DrawHLine(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t w, SSD1306_Color_t color)
{
    for (uint16_t i = 0U; i < w; i++) {
        SSD1306_DrawPixel(dev, (uint16_t)(x + i), y, color);
    }
}

void SSD1306_DrawVLine(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t h, SSD1306_Color_t color)
{
    for (uint16_t i = 0U; i < h; i++) {
        SSD1306_DrawPixel(dev, x, (uint16_t)(y + i), color);
    }
}

void SSD1306_DrawLine(SSD1306_t *dev, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, SSD1306_Color_t color)
{
    /* Algoritmo de Bresenham */
    int32_t dx  = (x1 >= x0) ? (int32_t)(x1 - x0) : (int32_t)(x0 - x1);
    int32_t sx  = (x0 < x1) ? 1 : -1;
    int32_t dy  = (y1 >= y0) ? -(int32_t)(y1 - y0) : -(int32_t)(y0 - y1);
    int32_t sy  = (y0 < y1) ? 1 : -1;
    int32_t err = dx + dy;

    int32_t cx = (int32_t)x0;
    int32_t cy = (int32_t)y0;

    for (;;) {
        if (cx >= 0 && cy >= 0) {
            SSD1306_DrawPixel(dev, (uint16_t)cx, (uint16_t)cy, color);
        }
        if (cx == (int32_t)x1 && cy == (int32_t)y1) {
            break;
        }
        int32_t e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            cx  += sx;
        }
        if (e2 <= dx) {
            err += dx;
            cy  += sy;
        }
    }
}

void SSD1306_DrawRect(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_Color_t color)
{
    if (w == 0U || h == 0U) {
        return;
    }
    SSD1306_DrawHLine(dev, x, y, w, color);
    SSD1306_DrawHLine(dev, x, (uint16_t)(y + h - 1U), w, color);
    SSD1306_DrawVLine(dev, x, y, h, color);
    SSD1306_DrawVLine(dev, (uint16_t)(x + w - 1U), y, h, color);
}

void SSD1306_FillRect(SSD1306_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_Color_t color)
{
    for (uint16_t row = 0U; row < h; row++) {
        SSD1306_DrawHLine(dev, x, (uint16_t)(y + row), w, color);
    }
}

void SSD1306_DrawCircle(SSD1306_t *dev, uint16_t x0, uint16_t y0, uint16_t r, SSD1306_Color_t color)
{
    int32_t x   = (int32_t)r;
    int32_t y   = 0;
    int32_t err = 1 - x;

    while (x >= y) {
        int32_t pts[8][2] = {
            { (int32_t)x0 + x, (int32_t)y0 + y },
            { (int32_t)x0 + y, (int32_t)y0 + x },
            { (int32_t)x0 - y, (int32_t)y0 + x },
            { (int32_t)x0 - x, (int32_t)y0 + y },
            { (int32_t)x0 - x, (int32_t)y0 - y },
            { (int32_t)x0 - y, (int32_t)y0 - x },
            { (int32_t)x0 + y, (int32_t)y0 - x },
            { (int32_t)x0 + x, (int32_t)y0 - y }
        };
        for (uint8_t i = 0U; i < 8U; i++) {
            if (pts[i][0] >= 0 && pts[i][1] >= 0) {
                SSD1306_DrawPixel(dev, (uint16_t)pts[i][0], (uint16_t)pts[i][1], color);
            }
        }
        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x + 1);
        }
    }
}

void SSD1306_DrawBitmap(SSD1306_t *dev, uint16_t x, uint16_t y,
                        const uint8_t *bitmap, uint16_t w, uint16_t h,
                        SSD1306_Color_t color)
{
    if (dev == NULL || bitmap == NULL) {
        return;
    }

    uint16_t byte_width = (uint16_t)((w + 7U) / 8U);

    for (uint16_t j = 0U; j < h; j++) {
        for (uint16_t i = 0U; i < w; i++) {
            if (bitmap[j * byte_width + (i / 8U)] & (0x80U >> (i & 7U))) {
                SSD1306_DrawPixel(dev, (uint16_t)(x + i), (uint16_t)(y + j), color);
            }
        }
    }
}

/* --------------------------------------------------------------------------
 * Texto (fonte 5x7 escalavel)
 * -------------------------------------------------------------------------- */

void SSD1306_SetCursor(SSD1306_t *dev, uint16_t x, uint16_t y)
{
    if (dev == NULL) {
        return;
    }
    dev->cursor_x = x;
    dev->cursor_y = y;
}

char SSD1306_WriteChar(SSD1306_t *dev, char ch, uint8_t scale, SSD1306_Color_t color)
{
    if (dev == NULL) {
        return 0;
    }

    if (scale == 0U) {
        scale = 1U;
    }

    if (ch == '\n') {
        dev->cursor_x = 0U;
        dev->cursor_y = (uint16_t)(dev->cursor_y + (SSD1306_FONT_HEIGHT + 1U) * scale);
        return ch;
    }
    if (ch == '\r') {
        dev->cursor_x = 0U;
        return ch;
    }

    uint8_t c = (uint8_t)ch;
    if (c < SSD1306_FONT_FIRST || c > SSD1306_FONT_LAST) {
        c = (uint8_t)'?';
    }

    uint16_t glyph_w = (uint16_t)(SSD1306_FONT_WIDTH * scale);
    uint16_t char_w  = (uint16_t)((SSD1306_FONT_WIDTH + 1U) * scale);
    uint16_t char_h  = (uint16_t)(SSD1306_FONT_HEIGHT * scale);

    if ((dev->cursor_x + glyph_w) > SSD1306_WIDTH || (dev->cursor_y + char_h) > SSD1306_HEIGHT) {
        return 0; /* Nao cabe na tela */
    }

    const uint8_t *glyph = ssd1306_font5x7[c - SSD1306_FONT_FIRST];

    for (uint8_t col = 0U; col < SSD1306_FONT_WIDTH; col++) {
        uint8_t line = glyph[col];
        for (uint8_t row = 0U; row < SSD1306_FONT_HEIGHT; row++) {
            if (line & (1U << row)) {
                if (scale == 1U) {
                    SSD1306_DrawPixel(dev,
                                      (uint16_t)(dev->cursor_x + col),
                                      (uint16_t)(dev->cursor_y + row),
                                      color);
                } else {
                    SSD1306_FillRect(dev,
                                     (uint16_t)(dev->cursor_x + col * scale),
                                     (uint16_t)(dev->cursor_y + row * scale),
                                     scale,
                                     scale,
                                     color);
                }
            }
        }
    }

    dev->cursor_x = (uint16_t)(dev->cursor_x + char_w);
    return ch;
}

char SSD1306_WriteString(SSD1306_t *dev, const char *str, uint8_t scale, SSD1306_Color_t color)
{
    if (dev == NULL || str == NULL) {
        return 0;
    }

    while (*str != '\0') {
        if (SSD1306_WriteChar(dev, *str, scale, color) != *str) {
            return *str;
        }
        str++;
    }
    return '\0'; /* Sucesso */
}
