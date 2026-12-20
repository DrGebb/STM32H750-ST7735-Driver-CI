/**
 * @file    mock_st7735_io.c
 * @brief   Mock st7735_io_t bus + virtual GRAM framebuffer for Unity tests.
 */

#include "mock_st7735_io.h"
#include "st7735_regs.h"
#include <string.h>

/* -------------------------------------------------------------------------- */
/* Private Helpers                                                            */
/* -------------------------------------------------------------------------- */
static void gram_write_pixel(mock_st7735_io_t *mock, uint16_t color)
{
    ++mock->pixel_writes;

    if ((mock->caset_x1 < mock->caset_x0) || (mock->raset_y1 < mock->raset_y0))
    {
        ++mock->oob_pixel_writes;
        return;
    }

    if ((mock->cur_x < mock->vp_x_off) ||
        (mock->cur_y < mock->vp_y_off) ||
        ((uint32_t)(mock->cur_x - mock->vp_x_off) >= (uint32_t)mock->vp_w) ||
        ((uint32_t)(mock->cur_y - mock->vp_y_off) >= (uint32_t)mock->vp_h))
    {
        ++mock->oob_pixel_writes;
    }
    else
    {
        const uint16_t lx = (uint16_t)(mock->cur_x - mock->vp_x_off);
        const uint16_t ly = (uint16_t)(mock->cur_y - mock->vp_y_off);
        if ((lx < MOCK_FB_MAX_W) && (ly < MOCK_FB_MAX_H))
        {
            mock->fb[ly][lx] = color;
        }
        else
        {
            ++mock->oob_pixel_writes;
        }
    }

    /* Advance GRAM cursor matching ST7735 auto-wrap */
    if (mock->cur_x < mock->caset_x1)
    {
        ++mock->cur_x;
    }
    else
    {
        mock->cur_x = mock->caset_x0;
        if (mock->cur_y < mock->raset_y1)
        {
            ++mock->cur_y;
        }
        else
        {
            mock->cur_y = mock->raset_y0;
        }
    }
}

static void decode_cur_params(mock_st7735_io_t *mock)
{
    if ((mock->cur_cmd == ST7735_CMD_CASET) && (mock->cur_param_len == 4U))
    {
        mock->caset_x0 = (uint16_t)(((uint16_t)mock->cur_params[0] << 8U) |
                                    mock->cur_params[1]);
        mock->caset_x1 = (uint16_t)(((uint16_t)mock->cur_params[2] << 8U) |
                                    mock->cur_params[3]);
    }
    else if ((mock->cur_cmd == ST7735_CMD_RASET) && (mock->cur_param_len == 4U))
    {
        mock->raset_y0 = (uint16_t)(((uint16_t)mock->cur_params[0] << 8U) |
                                    mock->cur_params[1]);
        mock->raset_y1 = (uint16_t)(((uint16_t)mock->cur_params[2] << 8U) |
                                    mock->cur_params[3]);
    }
    else if ((mock->cur_cmd == ST7735_CMD_MADCTL) && (mock->cur_param_len >= 1U))
    {
        mock->madctl = mock->cur_params[0];
    }
    else if ((mock->cur_cmd == ST7735_CMD_COLMOD) && (mock->cur_param_len >= 1U))
    {
        mock->colmod = mock->cur_params[0];
    }
}

/* -------------------------------------------------------------------------- */
/* st7735_io_t Callbacks                                                      */
/* -------------------------------------------------------------------------- */
static int mock_write_cmd(void *ctx, uint8_t cmd)
{
    mock_st7735_io_t *mock = (mock_st7735_io_t *)ctx;

    ++mock->write_cmd_calls;
    if ((mock->fail_cmd_at != 0U) &&
        (mock->write_cmd_calls == mock->fail_cmd_at))
    {
        return -1;
    }

    ++mock->cmd_count;
    if (mock->cmd_logged < MOCK_CMD_LOG_CAP)
    {
        const size_t idx = mock->cmd_logged++;
        mock->cmd_log[idx].cmd       = cmd;
        mock->cmd_log[idx].param_len = 0U;
        mock->has_active_cmd         = true;
        mock->active_cmd_idx         = idx;
    }
    else
    {
        mock->has_active_cmd = false;
    }

    mock->cur_cmd       = cmd;
    mock->cur_param_len = 0U;
    mock->ramwr_have_hi = false;

    switch (cmd)
    {
        case ST7735_CMD_SWRESET:
            mock->sleeping   = true;
            mock->display_on = false;
            mock->inverted   = false;
            mock->in_ramwr   = false;
            break;
        case ST7735_CMD_SLPIN:
            mock->sleeping = true;
            mock->in_ramwr = false;
            break;
        case ST7735_CMD_SLPOUT:
            mock->sleeping = false;
            mock->in_ramwr = false;
            break;
        case ST7735_CMD_INVOFF:
            mock->inverted = false;
            mock->in_ramwr = false;
            break;
        case ST7735_CMD_INVON:
            mock->inverted = true;
            mock->in_ramwr = false;
            break;
        case ST7735_CMD_DISPOFF:
            mock->display_on = false;
            mock->in_ramwr   = false;
            break;
        case ST7735_CMD_DISPON:
            mock->display_on = true;
            mock->in_ramwr   = false;
            break;
        case ST7735_CMD_RAMWR:
            mock->in_ramwr = true;
            mock->cur_x    = mock->caset_x0;
            mock->cur_y    = mock->raset_y0;
            break;
        default:
            mock->in_ramwr = false;
            break;
    }

    return 0;
}

static int mock_write_data(void *ctx, const uint8_t *data, size_t len)
{
    mock_st7735_io_t *mock = (mock_st7735_io_t *)ctx;

    ++mock->write_data_calls;
    if ((mock->fail_data_at != 0U) &&
        (mock->write_data_calls == mock->fail_data_at))
    {
        return -1;
    }
    if (data == NULL)
    {
        return -1;
    }

    mock->write_data_bytes += len;

    if (mock->in_ramwr)
    {
        for (size_t i = 0U; i < len; ++i)
        {
            if (!mock->ramwr_have_hi)
            {
                mock->ramwr_hi      = data[i];
                mock->ramwr_have_hi = true;
            }
            else
            {
                const uint16_t px = (uint16_t)(((uint16_t)mock->ramwr_hi << 8U) |
                                               data[i]);
                mock->ramwr_have_hi = false;
                gram_write_pixel(mock, px);
            }
        }
    }
    else
    {
        for (size_t i = 0U; i < len; ++i)
        {
            if (mock->has_active_cmd)
            {
                mock_cmd_entry_t *e = &mock->cmd_log[mock->active_cmd_idx];
                if (e->param_len < MOCK_CMD_PARAM_CAP)
                {
                    e->params[e->param_len++] = data[i];
                }
            }

            if (mock->cur_param_len < sizeof(mock->cur_params))
            {
                mock->cur_params[mock->cur_param_len++] = data[i];
                decode_cur_params(mock);
            }
        }
    }

    return 0;
}

static int mock_fill_color(void *ctx, uint16_t color_rgb565, size_t pixel_count)
{
    mock_st7735_io_t *mock = (mock_st7735_io_t *)ctx;

    ++mock->fill_color_calls;
    if ((mock->fail_fill_at != 0U) &&
        (mock->fill_color_calls == mock->fail_fill_at))
    {
        return -1;
    }

    mock->fill_color_pixels += pixel_count;
    if (mock->in_ramwr)
    {
        for (size_t i = 0U; i < pixel_count; ++i)
        {
            gram_write_pixel(mock, color_rgb565);
        }
    }

    return 0;
}

static int mock_set_reset(void *ctx, bool active)
{
    mock_st7735_io_t *mock = (mock_st7735_io_t *)ctx;

    ++mock->reset_calls;
    mock->reset_last_active = active;
    if ((mock->fail_reset_at != 0U) &&
        (mock->reset_calls == mock->fail_reset_at))
    {
        return -1;
    }
    return 0;
}

static int mock_set_backlight(void *ctx, uint8_t percent)
{
    mock_st7735_io_t *mock = (mock_st7735_io_t *)ctx;

    ++mock->backlight_calls;
    mock->backlight_last_pct = percent;
    if ((mock->fail_backlight_at != 0U) &&
        (mock->backlight_calls == mock->fail_backlight_at))
    {
        return -1;
    }
    return 0;
}

static void mock_delay_ms(void *ctx, uint32_t ms)
{
    mock_st7735_io_t *mock = (mock_st7735_io_t *)ctx;

    ++mock->delay_calls;
    mock->delay_last_ms   = ms;
    mock->delay_total_ms += ms;
}

/* -------------------------------------------------------------------------- */
/* Public Mock API                                                            */
/* -------------------------------------------------------------------------- */
void mock_st7735_io_reset(mock_st7735_io_t *mock)
{
    if (mock == NULL)
    {
        return;
    }

    memset(mock, 0, sizeof(*mock));
    mock->vp_w     = MOCK_FB_MAX_W;
    mock->vp_h     = MOCK_FB_MAX_H;
    mock->sleeping = true;
}

void mock_st7735_io_bind(mock_st7735_io_t *mock, st7735_io_t *io)
{
    if ((mock == NULL) || (io == NULL))
    {
        return;
    }

    io->ctx           = mock;
    io->write_cmd     = mock_write_cmd;
    io->write_data    = mock_write_data;
    io->fill_color    = mock_fill_color;
    io->set_reset     = mock_set_reset;
    io->set_backlight = mock_set_backlight;
    io->delay_ms      = mock_delay_ms;
}

void mock_st7735_set_viewport(mock_st7735_io_t *mock,
                              uint16_t w, uint16_t h,
                              uint16_t x_off, uint16_t y_off)
{
    if (mock == NULL)
    {
        return;
    }
    mock->vp_w     = w;
    mock->vp_h     = h;
    mock->vp_x_off = x_off;
    mock->vp_y_off = y_off;
}

void mock_st7735_fb_fill(mock_st7735_io_t *mock, uint16_t color)
{
    if (mock == NULL)
    {
        return;
    }
    for (uint16_t y = 0U; y < MOCK_FB_MAX_H; ++y)
    {
        for (uint16_t x = 0U; x < MOCK_FB_MAX_W; ++x)
        {
            mock->fb[y][x] = color;
        }
    }
}

uint16_t mock_st7735_fb_get(const mock_st7735_io_t *mock,
                            uint16_t x, uint16_t y)
{
    if ((mock == NULL) || (x >= MOCK_FB_MAX_W) || (y >= MOCK_FB_MAX_H))
    {
        return 0x0000U;
    }
    return mock->fb[y][x];
}

const mock_cmd_entry_t *mock_st7735_find_cmd(const mock_st7735_io_t *mock,
                                             uint8_t cmd,
                                             size_t occurrence)
{
    size_t seen = 0U;
    if (mock == NULL)
    {
        return NULL;
    }

    for (size_t i = 0U; i < mock->cmd_logged; ++i)
    {
        if (mock->cmd_log[i].cmd == cmd)
        {
            if (seen == occurrence)
            {
                return &mock->cmd_log[i];
            }
            ++seen;
        }
    }
    return NULL;
}

const mock_cmd_entry_t *mock_st7735_last_cmd(const mock_st7735_io_t *mock,
                                             uint8_t cmd)
{
    const mock_cmd_entry_t *found = NULL;
    if (mock == NULL)
    {
        return NULL;
    }

    for (size_t i = 0U; i < mock->cmd_logged; ++i)
    {
        if (mock->cmd_log[i].cmd == cmd)
        {
            found = &mock->cmd_log[i];
        }
    }
    return found;
}