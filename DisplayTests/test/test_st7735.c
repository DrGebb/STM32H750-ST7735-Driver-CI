/**
 * @file    test_st7735.c
 * @brief   Unity 2.5.0 unit tests for ST7735 core driver (drivers/st7735).
 */

#include "unity.h"
#include "mock_st7735_io.h"
#include "st7735.h"
#include "st7735_regs.h"

#define TEST_SENTINEL_COLOR  0xDEADU

extern mock_st7735_io_t g_mock_io;

static st7735_t    s_dev;
static st7735_io_t s_io;

static void setup_hannstar(bool with_fill_cb)
{
    mock_st7735_io_bind(&g_mock_io, &s_io);
    s_io.set_reset = NULL;
    if (!with_fill_cb)
    {
        s_io.fill_color = NULL;
    }

    const st7735_status_t st = st7735_init(&s_dev, &s_io,
                                           &st7735_cfg_weact_096_hannstar);
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st);

    mock_st7735_set_viewport(&g_mock_io,
                             st7735_get_width(&s_dev),
                             st7735_get_height(&s_dev),
                             s_dev.x_offset,
                             s_dev.y_offset);
    mock_st7735_fb_fill(&g_mock_io, TEST_SENTINEL_COLOR);
    g_mock_io.pixel_writes     = 0U;
    g_mock_io.oob_pixel_writes = 0U;
}

/* -------------------------------------------------------------------------- */
/* Validation & Uninitialized Guard Tests                                     */
/* -------------------------------------------------------------------------- */
static void test_init_rejects_null_and_bad_params(void)
{
    mock_st7735_io_bind(&g_mock_io, &s_io);
    st7735_cfg_t cfg = st7735_cfg_weact_096_hannstar;

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL, st7735_init(NULL, &s_io, &cfg));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL, st7735_init(&s_dev, NULL, &cfg));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL, st7735_init(&s_dev, &s_io, NULL));

    s_io.write_cmd = NULL;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_init(&s_dev, &s_io, &cfg));

    mock_st7735_io_bind(&g_mock_io, &s_io);
    s_io.write_data = NULL;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_init(&s_dev, &s_io, &cfg));

    mock_st7735_io_bind(&g_mock_io, &s_io);
    s_io.delay_ms = NULL;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_init(&s_dev, &s_io, &cfg));

    mock_st7735_io_bind(&g_mock_io, &s_io);
    cfg.native_width = 0U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_init(&s_dev, &s_io, &cfg));

    cfg = st7735_cfg_weact_096_hannstar;
    cfg.native_height = 0U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_init(&s_dev, &s_io, &cfg));

    cfg = st7735_cfg_weact_096_hannstar;
    cfg.rotation = (st7735_rotation_t)4U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_init(&s_dev, &s_io, &cfg));
}

static void test_api_rejects_uninitialized_device(void)
{
    st7735_t uninit = { 0 };
    uint16_t px = 0x1234U;

    TEST_ASSERT_EQUAL_UINT16(0U, st7735_get_width(NULL));
    TEST_ASSERT_EQUAL_UINT16(0U, st7735_get_width(&uninit));
    TEST_ASSERT_EQUAL_UINT16(0U, st7735_get_height(&uninit));

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_set_rotation(&uninit, ST7735_ROT_PORTRAIT));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT, st7735_set_invert(&uninit, true));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_set_display_on(&uninit, true));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT, st7735_set_sleep(&uninit, false));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_set_backlight(&uninit, 50U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_set_window(&uninit, 0U, 0U, 10U, 10U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_draw_pixel(&uninit, 0U, 0U, px));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_fill_rect(&uninit, 0U, 0U, 2U, 2U, px));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_fill_screen(&uninit, px));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_push_rgb565(&uninit, &px, 1U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_blit_rgb565(&uninit, 0U, 0U, 1U, 1U, &px));
}

/* -------------------------------------------------------------------------- */
/* Init Sequence, Offsets & Rotation Tests                                    */
/* -------------------------------------------------------------------------- */
static void test_init_hannstar_sequence_and_state(void)
{
    setup_hannstar(true);

    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.reset_calls);
    TEST_ASSERT_FALSE(g_mock_io.sleeping);
    TEST_ASSERT_TRUE(g_mock_io.inverted);
    TEST_ASSERT_TRUE(g_mock_io.display_on);
    TEST_ASSERT_EQUAL_HEX8(ST7735_COLMOD_RGB565, g_mock_io.colmod);
    TEST_ASSERT_EQUAL_HEX8(0xA8U, g_mock_io.madctl);  /* MY | MV | BGR */

    TEST_ASSERT_EQUAL_UINT16(160U, st7735_get_width(&s_dev));
    TEST_ASSERT_EQUAL_UINT16(80U, st7735_get_height(&s_dev));
    TEST_ASSERT_EQUAL_UINT16(1U, g_mock_io.caset_x0);
    TEST_ASSERT_EQUAL_UINT16(160U, g_mock_io.caset_x1);
    TEST_ASSERT_EQUAL_UINT16(26U, g_mock_io.raset_y0);
    TEST_ASSERT_EQUAL_UINT16(105U, g_mock_io.raset_y1);

    /* Ensure zero-argument commands really send 0 parameter bytes */
    const mock_cmd_entry_t *slp = mock_st7735_find_cmd(&g_mock_io,
                                                       ST7735_CMD_SLPOUT, 0U);
    const mock_cmd_entry_t *nor = mock_st7735_find_cmd(&g_mock_io,
                                                       ST7735_CMD_NORON, 0U);
    const mock_cmd_entry_t *dsp = mock_st7735_find_cmd(&g_mock_io,
                                                       ST7735_CMD_DISPON, 0U);
    TEST_ASSERT_NOT_NULL(slp);
    TEST_ASSERT_NOT_NULL(nor);
    TEST_ASSERT_NOT_NULL(dsp);
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)slp->param_len);
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)nor->param_len);
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)dsp->param_len);

    /* Verify gamma tables length (16 bytes each) */
    const mock_cmd_entry_t *gp = mock_st7735_find_cmd(&g_mock_io,
                                                      ST7735_CMD_GMCTRP1, 0U);
    const mock_cmd_entry_t *gn = mock_st7735_find_cmd(&g_mock_io,
                                                      ST7735_CMD_GMCTRN1, 0U);
    TEST_ASSERT_NOT_NULL(gp);
    TEST_ASSERT_NOT_NULL(gn);
    TEST_ASSERT_EQUAL_UINT32(16U, (uint32_t)gp->param_len);
    TEST_ASSERT_EQUAL_UINT32(16U, (uint32_t)gn->param_len);

    /* SWRESET(120) + SLPOUT(120) + NORON(10) + DISPON(10) */
    TEST_ASSERT_EQUAL_UINT32(260U, g_mock_io.delay_total_ms);
}

static void test_init_boe_and_optional_hw_reset(void)
{
    mock_st7735_io_bind(&g_mock_io, &s_io);

    const st7735_status_t st = st7735_init(&s_dev, &s_io,
                                           &st7735_cfg_weact_096_boe);
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st);

    TEST_ASSERT_EQUAL_UINT32(2U, g_mock_io.reset_calls);
    TEST_ASSERT_FALSE(g_mock_io.reset_last_active);
    TEST_ASSERT_FALSE(g_mock_io.inverted);
    TEST_ASSERT_EQUAL_HEX8(0xA0U, g_mock_io.madctl);  /* MY | MV (RGB) */

    /* BOE landscape offsets: x=0, y=24 */
    TEST_ASSERT_EQUAL_UINT16(0U, g_mock_io.caset_x0);
    TEST_ASSERT_EQUAL_UINT16(159U, g_mock_io.caset_x1);
    TEST_ASSERT_EQUAL_UINT16(24U, g_mock_io.raset_y0);
    TEST_ASSERT_EQUAL_UINT16(103U, g_mock_io.raset_y1);
}

static void test_rotation_updates_dims_madctl_and_offsets(void)
{
    setup_hannstar(true);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_set_rotation(&s_dev, ST7735_ROT_PORTRAIT));
    TEST_ASSERT_EQUAL_UINT16(80U, st7735_get_width(&s_dev));
    TEST_ASSERT_EQUAL_UINT16(160U, st7735_get_height(&s_dev));
    TEST_ASSERT_EQUAL_HEX8(0xC8U, g_mock_io.madctl);
    TEST_ASSERT_EQUAL_UINT16(26U, g_mock_io.caset_x0);
    TEST_ASSERT_EQUAL_UINT16(105U, g_mock_io.caset_x1);
    TEST_ASSERT_EQUAL_UINT16(1U, g_mock_io.raset_y0);
    TEST_ASSERT_EQUAL_UINT16(160U, g_mock_io.raset_y1);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_set_rotation(&s_dev, ST7735_ROT_PORTRAIT_180));
    TEST_ASSERT_EQUAL_HEX8(0x08U, g_mock_io.madctl);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_set_rotation(&s_dev, ST7735_ROT_LANDSCAPE));
    TEST_ASSERT_EQUAL_UINT16(160U, st7735_get_width(&s_dev));
    TEST_ASSERT_EQUAL_UINT16(80U, st7735_get_height(&s_dev));
    TEST_ASSERT_EQUAL_HEX8(0x68U, g_mock_io.madctl);
    TEST_ASSERT_EQUAL_UINT16(1U, g_mock_io.caset_x0);
    TEST_ASSERT_EQUAL_UINT16(160U, g_mock_io.caset_x1);
    TEST_ASSERT_EQUAL_UINT16(26U, g_mock_io.raset_y0);
    TEST_ASSERT_EQUAL_UINT16(105U, g_mock_io.raset_y1);

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_set_rotation(&s_dev, (st7735_rotation_t)99U));
}

/* -------------------------------------------------------------------------- */
/* Window Bounds, Drawing & Fallback Tests                                    */
/* -------------------------------------------------------------------------- */
static void test_set_window_bounds_and_overflow(void)
{
    setup_hannstar(true);

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_set_window(&s_dev, 0U, 0U, 0U, 10U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_set_window(&s_dev, 0U, 0U, 10U, 0U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_OUT_OF_RANGE,
                          st7735_set_window(&s_dev, 160U, 0U, 1U, 1U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_OUT_OF_RANGE,
                          st7735_set_window(&s_dev, 159U, 0U, 2U, 1U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_OUT_OF_RANGE,
                          st7735_set_window(&s_dev, 0U, 79U, 1U, 2U));
    /* uint16_t wrap-around guard */
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_OUT_OF_RANGE,
                          st7735_set_window(&s_dev, 65535U, 0U, 10U, 1U));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_OUT_OF_RANGE,
                          st7735_set_window(&s_dev, 0U, 65535U, 1U, 10U));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_set_window(&s_dev, 0U, 0U, 160U, 80U));
}

static void test_fill_rect_fast_cb_and_fallback(void)
{
    /* Fast fill_color callback path */
    setup_hannstar(true);
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_rect(&s_dev, 10U, 5U, 4U, 3U, 0xF800U));
    TEST_ASSERT_EQUAL_UINT32(1U, g_mock_io.fill_color_calls);
    TEST_ASSERT_EQUAL_UINT32(12U, (uint32_t)g_mock_io.fill_color_pixels);
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
    TEST_ASSERT_EQUAL_HEX16(0xF800U, mock_st7735_fb_get(&g_mock_io, 10U, 5U));
    TEST_ASSERT_EQUAL_HEX16(0xF800U, mock_st7735_fb_get(&g_mock_io, 13U, 7U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 9U, 5U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 14U, 7U));

    /* Fallback path when fill_color == NULL */
    mock_st7735_io_reset(&g_mock_io);
    setup_hannstar(false);
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_rect(&s_dev, 2U, 3U, 4U, 2U, 0x1234U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.fill_color_calls);
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_st7735_fb_get(&g_mock_io, 2U, 3U));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_st7735_fb_get(&g_mock_io, 5U, 4U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 6U, 4U));
}

static void test_draw_pixel_big_endian_wire_order(void)
{
    setup_hannstar(true);
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_pixel(&s_dev, 5U, 7U, 0xABCDU));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
    TEST_ASSERT_EQUAL_HEX16(0xABCDU, mock_st7735_fb_get(&g_mock_io, 5U, 7U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 6U, 7U));
}

static void test_blit_and_push_rgb565(void)
{
    static const uint16_t s_px[4] = { 0x1122U, 0x3344U, 0x5566U, 0x7788U };
    setup_hannstar(true);

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_blit_rgb565(&s_dev, 0U, 0U, 2U, 2U, NULL));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_push_rgb565(&s_dev, NULL, 4U));
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_push_rgb565(&s_dev, s_px, 0U));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_blit_rgb565(&s_dev, 3U, 4U, 2U, 2U, s_px));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
    TEST_ASSERT_EQUAL_HEX16(0x1122U, mock_st7735_fb_get(&g_mock_io, 3U, 4U));
    TEST_ASSERT_EQUAL_HEX16(0x3344U, mock_st7735_fb_get(&g_mock_io, 4U, 4U));
    TEST_ASSERT_EQUAL_HEX16(0x5566U, mock_st7735_fb_get(&g_mock_io, 3U, 5U));
    TEST_ASSERT_EQUAL_HEX16(0x7788U, mock_st7735_fb_get(&g_mock_io, 4U, 5U));
}

/* -------------------------------------------------------------------------- */
/* Backlight, Power & IO Error Propagation                                    */
/* -------------------------------------------------------------------------- */
static void test_backlight_and_power_controls(void)
{
    setup_hannstar(true);

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM, st7735_set_backlight(&s_dev, 101U));
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_backlight(&s_dev, 75U));
    TEST_ASSERT_EQUAL_UINT32(1U, g_mock_io.backlight_calls);
    TEST_ASSERT_EQUAL_UINT8(75U, g_mock_io.backlight_last_pct);

    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_invert(&s_dev, false));
    TEST_ASSERT_FALSE(g_mock_io.inverted);
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_invert(&s_dev, true));
    TEST_ASSERT_TRUE(g_mock_io.inverted);

    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_display_on(&s_dev, false));
    TEST_ASSERT_FALSE(g_mock_io.display_on);
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_display_on(&s_dev, true));
    TEST_ASSERT_TRUE(g_mock_io.display_on);

    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_sleep(&s_dev, true));
    TEST_ASSERT_TRUE(g_mock_io.sleeping);
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_sleep(&s_dev, false));
    TEST_ASSERT_FALSE(g_mock_io.sleeping);

    /* Optional backlight callback: NULL is a safe no-op */
    s_dev.io.set_backlight = NULL;
    TEST_ASSERT_EQUAL_INT(ST7735_OK, st7735_set_backlight(&s_dev, 50U));
}

static void test_io_error_propagation(void)
{
    int32_t bl_status;

    /* Initialization: command IO error. */
    mock_st7735_io_reset(&g_mock_io);
    mock_st7735_io_bind(&g_mock_io, &s_io);

    g_mock_io.write_cmd_calls = 0U;
    g_mock_io.fail_cmd_at     = 1U;

    TEST_ASSERT_EQUAL_INT_MESSAGE(
        ST7735_ERR_IO,
        st7735_init(&s_dev, &s_io, &st7735_cfg_weact_096_hannstar),
        "init: command IO error was not propagated");

    TEST_ASSERT_FALSE(s_dev.is_initialized);

    /* Prepare initialized device for further tests. */
    mock_st7735_io_reset(&g_mock_io);
    setup_hannstar(true);

    /* Reset counters before individual error tests. */
    g_mock_io.write_cmd_calls  = 0U;
    g_mock_io.write_data_calls = 0U;
    g_mock_io.fill_color_calls = 0U;

    /* Fill rectangle: fill callback error. */
    g_mock_io.fail_fill_at = 1U;

    TEST_ASSERT_EQUAL_INT_MESSAGE(
        ST7735_ERR_IO,
        st7735_fill_rect(&s_dev, 0U, 0U, 2U, 2U, 0xFFFFU),
        "fill_rect: fill callback error was not propagated");

    /* Draw pixel: data callback error. */
    g_mock_io.fail_fill_at     = 0U;
    g_mock_io.write_data_calls = 0U;
    g_mock_io.fail_data_at     = 1U;

    TEST_ASSERT_EQUAL_INT_MESSAGE(
        ST7735_ERR_IO,
        st7735_draw_pixel(&s_dev, 1U, 1U, 0xFFFFU),
        "draw_pixel: data callback error was not propagated");

    /* Backlight: callback error. */
    g_mock_io.fail_data_at      = 0U;
    g_mock_io.backlight_calls   = 0U;
    g_mock_io.fail_backlight_at = 1U;

    bl_status = st7735_set_backlight(&s_dev, 100U);

    TEST_ASSERT_EQUAL_UINT_MESSAGE(
        1U,
        g_mock_io.backlight_calls,
        "Backlight callback was not called");

    TEST_ASSERT_EQUAL_INT_MESSAGE(
        ST7735_ERR_IO,
        bl_status,
        "set_backlight: callback error was not propagated");
}


/* -------------------------------------------------------------------------- */
/* Test Suite Runner                                                          */
/* -------------------------------------------------------------------------- */
void run_test_st7735(void)
{
    RUN_TEST(test_init_rejects_null_and_bad_params);
    RUN_TEST(test_api_rejects_uninitialized_device);
    RUN_TEST(test_init_hannstar_sequence_and_state);
    RUN_TEST(test_init_boe_and_optional_hw_reset);
    RUN_TEST(test_rotation_updates_dims_madctl_and_offsets);
    RUN_TEST(test_set_window_bounds_and_overflow);
    RUN_TEST(test_fill_rect_fast_cb_and_fallback);
    RUN_TEST(test_draw_pixel_big_endian_wire_order);
    RUN_TEST(test_blit_and_push_rgb565);
    RUN_TEST(test_backlight_and_power_controls);
    RUN_TEST(test_io_error_propagation);
}