/**
 * @file    mock_st7735_io.h
 * @brief   Mock st7735_io_t bus + virtual GRAM framebuffer for Unity tests.
 */

#ifndef MOCK_ST7735_IO_H
#define MOCK_ST7735_IO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "st7735.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef MOCK_CMD_LOG_CAP
#define MOCK_CMD_LOG_CAP    64U
#endif

#ifndef MOCK_CMD_PARAM_CAP
#define MOCK_CMD_PARAM_CAP  20U
#endif

#ifndef MOCK_FB_MAX_W
#define MOCK_FB_MAX_W       160U
#endif

#ifndef MOCK_FB_MAX_H
#define MOCK_FB_MAX_H       160U
#endif

typedef struct
{
    uint8_t cmd;
    uint8_t params[MOCK_CMD_PARAM_CAP];
    size_t  param_len;
} mock_cmd_entry_t;

typedef struct
{
    /* Command log */
    mock_cmd_entry_t cmd_log[MOCK_CMD_LOG_CAP];
    size_t           cmd_count;       /* Total commands seen */
    size_t           cmd_logged;      /* Stored entries (<= MOCK_CMD_LOG_CAP) */
    bool             has_active_cmd;
    size_t           active_cmd_idx;

    /* Call & timing counters */
    uint32_t write_cmd_calls;
    uint32_t write_data_calls;
    size_t   write_data_bytes;
    uint32_t fill_color_calls;
    size_t   fill_color_pixels;
    uint32_t reset_calls;
    bool     reset_last_active;
    uint32_t backlight_calls;
    uint8_t  backlight_last_pct;
    uint32_t delay_calls;
    uint32_t delay_total_ms;
    uint32_t delay_last_ms;

    /* Fault injection (1-based call index to fail with -1; 0 = disabled) */
    uint32_t fail_cmd_at;
    uint32_t fail_data_at;
    uint32_t fail_fill_at;
    uint32_t fail_reset_at;
    uint32_t fail_backlight_at;

    /* Decoded controller state */
    uint8_t  madctl;
    uint8_t  colmod;
    bool     inverted;
    bool     display_on;
    bool     sleeping;

    /* Address window registers (raw GRAM coordinates) */
    uint16_t caset_x0;
    uint16_t caset_x1;
    uint16_t raset_y0;
    uint16_t raset_y1;
    uint16_t cur_x;
    uint16_t cur_y;
    bool     in_ramwr;
    bool     ramwr_have_hi;
    uint8_t  ramwr_hi;
    /* Independent command decoder (works even after cmd_log is full) */
    uint8_t  cur_cmd;
    uint8_t  cur_params[4];
    size_t   cur_param_len;

    /* Virtual display viewport & GRAM pixel capture */
    uint16_t vp_w;
    uint16_t vp_h;
    uint16_t vp_x_off;
    uint16_t vp_y_off;
    uint32_t pixel_writes;
    uint32_t oob_pixel_writes;
    uint16_t fb[MOCK_FB_MAX_H][MOCK_FB_MAX_W];

} mock_st7735_io_t;

void mock_st7735_io_reset(mock_st7735_io_t *mock);
void mock_st7735_io_bind(mock_st7735_io_t *mock, st7735_io_t *io);

void mock_st7735_set_viewport(mock_st7735_io_t *mock,
                              uint16_t w, uint16_t h,
                              uint16_t x_off, uint16_t y_off);

void     mock_st7735_fb_fill(mock_st7735_io_t *mock, uint16_t color);
uint16_t mock_st7735_fb_get(const mock_st7735_io_t *mock,
                            uint16_t x, uint16_t y);

/* Find N-th occurrence (0-based) or last occurrence of command opcode */
const mock_cmd_entry_t *mock_st7735_find_cmd(const mock_st7735_io_t *mock,
                                             uint8_t cmd,
                                             size_t occurrence);

const mock_cmd_entry_t *mock_st7735_last_cmd(const mock_st7735_io_t *mock,
                                             uint8_t cmd);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_ST7735_IO_H */