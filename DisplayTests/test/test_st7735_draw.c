/**
 * @file    test_st7735_draw.c
 * @brief   Unity 2.5.0 unit tests for 2D primitives (drivers/gfx/st7735_draw).
 */

#include "unity.h"
#include "mock_st7735_io.h"
#include "st7735_draw.h"

#define TEST_SENTINEL  0x2222U
#define TEST_FG        0xF800U
#define TEST_BG        0x001FU

extern mock_st7735_io_t g_mock_io;

static st7735_t    s_dev;
static st7735_io_t s_io;

static void setup_screen(void)
{
    mock_st7735_io_bind(&g_mock_io, &s_io);
    s_io.set_reset = NULL;
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_init(&s_dev, &s_io,
                                      &st7735_cfg_weact_096_hannstar));

    mock_st7735_set_viewport(&g_mock_io,
                             st7735_get_width(&s_dev),
                             st7735_get_height(&s_dev),
                             s_dev.x_offset,
                             s_dev.y_offset);
    mock_st7735_fb_fill(&g_mock_io, TEST_SENTINEL);
    g_mock_io.oob_pixel_writes = 0U;
}

/* -------------------------------------------------------------------------- */
/* Color & Line Tests                                                         */
/* -------------------------------------------------------------------------- */
static void test_color_lerp_endpoints_and_midpoint(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x1A2BU, st7735_color_lerp(0x1A2BU, 0xE5D4U, 0U));
    TEST_ASSERT_EQUAL_HEX16(0xE5D4U, st7735_color_lerp(0x1A2BU, 0xE5D4U, 255U));
    TEST_ASSERT_EQUAL_HEX16(0x8410U, st7735_color_lerp(ST7735_COLOR_BLACK,
                                                       ST7735_COLOR_WHITE, 128U));
}

static void test_draw_line_axis_diagonal_and_clipping(void)
{
    setup_screen();

    /* Reversed horizontal */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_line(&s_dev, 20, 10, 10, 10, TEST_FG));
    for (uint16_t x = 10U; x <= 20U; ++x)
    {
        TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, x, 10U));
    }
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 9U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 21U, 10U));

    /* Reversed vertical */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_line(&s_dev, 5, 30, 5, 20, TEST_FG));
    for (uint16_t y = 20U; y <= 30U; ++y)
    {
        TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 5U, y));
    }
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 5U, 19U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 5U, 31U));

    /* Diagonal */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_line(&s_dev, 40, 40, 50, 50, TEST_FG));
    for (uint16_t i = 0U; i <= 10U; ++i)
    {
        TEST_ASSERT_EQUAL_HEX16(TEST_FG,
                                mock_st7735_fb_get(&g_mock_io,
                                                   (uint16_t)(40U + i),
                                                   (uint16_t)(40U + i)));
    }

    /* Clipping outside display bounds must not write OOB pixels */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_line(&s_dev, -10, 5, 5, 5, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 0U, 5U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 5U, 5U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 6U, 5U));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_line(&s_dev, -5, -5, 165, 85, TEST_FG));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_draw_polyline_and_null_guard(void)
{
    static const st7735_point_t s_pts[3] =
    {
        { 10U, 10U }, { 20U, 10U }, { 20U, 20U }
    };
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_draw_polyline(&s_dev, NULL, 3U, TEST_FG));
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_polyline(&s_dev, s_pts, 1U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 10U, 10U));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_polyline(&s_dev, s_pts, 3U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 15U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 20U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 20U, 15U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

/* -------------------------------------------------------------------------- */
/* Rectangles, Rounded Rectangles & Gradient Tests                            */
/* -------------------------------------------------------------------------- */
static void test_draw_rect_thick_and_full_fill(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_draw_rect_thick(&s_dev, 0U, 0U, 0U, 10U, 1U, TEST_FG));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_draw_rect_thick(&s_dev, 0U, 0U, 10U, 10U, 0U, TEST_FG));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_rect_thick(&s_dev, 20U, 20U, 10U, 10U, 2U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 20U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 21U, 21U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 22U, 22U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 27U, 27U));

    /* Thickness >= half size fills entire rectangle */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_rect_thick(&s_dev, 40U, 20U, 10U, 10U, 6U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 44U, 24U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_round_rect_draw_and_fill_no_gaps_and_clamp(void)
{
    setup_screen();

    /* Filled rounded rect r=3 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_round_rect(&s_dev, 10U, 10U, 20U, 12U, 3U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 29U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 10U, 21U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 29U, 21U));
    for (uint16_t y = 10U; y <= 21U; ++y)
    {
        TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 19U, y));
    }
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 10U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 29U, 15U));

    /* Radius r=1 corner regression test */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_round_rect(&s_dev, 40U, 10U, 10U, 6U, 1U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 40U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 49U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 40U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 49U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 41U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 48U, 15U));

    /* Radius clamping (r > min(w,h)/2) */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_round_rect(&s_dev, 60U, 10U, 10U, 10U, 50U, TEST_FG));

    /* Outlined rounded rect leaves interior untouched */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_round_rect(&s_dev, 80U, 10U, 12U, 10U, 3U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 80U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 85U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 85U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 85U, 19U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_fill_gradient_v_endpoints(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_gradient_v(&s_dev, 0U, 0U, 5U, 10U,
                                                 ST7735_COLOR_BLACK,
                                                 ST7735_COLOR_WHITE));
    TEST_ASSERT_EQUAL_HEX16(ST7735_COLOR_BLACK,
                            mock_st7735_fb_get(&g_mock_io, 2U, 0U));
    TEST_ASSERT_EQUAL_HEX16(ST7735_COLOR_WHITE,
                            mock_st7735_fb_get(&g_mock_io, 2U, 9U));
    const uint16_t mid = mock_st7735_fb_get(&g_mock_io, 2U, 5U);
    TEST_ASSERT_TRUE((mid > ST7735_COLOR_BLACK) && (mid < ST7735_COLOR_WHITE));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_gradient_v(&s_dev, 10U, 0U, 4U, 1U,
                                                 TEST_FG, TEST_BG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 10U, 0U));
}

/* -------------------------------------------------------------------------- */
/* Circles, Triangles & 1-bpp Bitmap Tests                                    */
/* -------------------------------------------------------------------------- */
static void test_draw_and_fill_circle_including_small_radii(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_circle(&s_dev, 10, 10, 0U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 10U, 10U));

    /* Filled circle r=4: verify full vertical span (no missing rows) */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_circle(&s_dev, 30, 30, 4U, TEST_FG));
    for (uint16_t y = 26U; y <= 34U; ++y)
    {
        TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 30U, y));
    }
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 26U, 30U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 34U, 30U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 26U, 26U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 34U, 34U));

    /* Outlined circle leaves center untouched */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_circle(&s_dev, 60, 40, 5U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 60U, 40U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 60U, 35U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 65U, 40U));

    /* Clipping near top-left edge */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_circle(&s_dev, 1, 1, 5U, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 0U, 0U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 5U, 1U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_triangle_draw_and_fill_including_degenerate(void)
{
    setup_screen();

    /* Degenerate horizontal triangle */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_triangle(&s_dev, 10, 20, 30, 20, 20, 20, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 10U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 30U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 20U, 19U));

    /* Normal triangle */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_fill_triangle(&s_dev, 60, 10, 50, 30, 70, 30, TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 60U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 50U, 30U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 70U, 30U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 60U, 24U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 50U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 70U, 10U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_draw_bitmap_1bpp_opaque_transparent_and_clip(void)
{
    /* 4x2 MSB-first: row0 = 1010, row1 = 0101 */
    static const uint8_t s_bmp[2] = { 0xA0U, 0x50U };
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_draw_bitmap_1bpp(&s_dev, 0U, 0U, 4U, 2U,
                                                  NULL, TEST_FG, TEST_BG, false));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_draw_bitmap_1bpp(&s_dev, 0U, 0U, 0U, 2U,
                                                  s_bmp, TEST_FG, TEST_BG, false));

    /* Opaque */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_bitmap_1bpp(&s_dev, 10U, 10U, 4U, 2U,
                                                  s_bmp, TEST_FG, TEST_BG, false));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 11U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 10U, 11U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 11U, 11U));

    /* Transparent */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_bitmap_1bpp(&s_dev, 20U, 10U, 4U, 2U,
                                                  s_bmp, TEST_FG, TEST_BG, true));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 20U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 21U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL, mock_st7735_fb_get(&g_mock_io, 20U, 11U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 21U, 11U));

    /* Clipped at bottom-right corner */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_draw_bitmap_1bpp(&s_dev, 158U, 79U, 4U, 2U,
                                                  s_bmp, TEST_FG, TEST_BG, false));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 158U, 79U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 159U, 79U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

/* -------------------------------------------------------------------------- */
/* Test Suite Runner                                                          */
/* -------------------------------------------------------------------------- */
void run_test_st7735_draw(void)
{
    RUN_TEST(test_color_lerp_endpoints_and_midpoint);
    RUN_TEST(test_draw_line_axis_diagonal_and_clipping);
    RUN_TEST(test_draw_polyline_and_null_guard);
    RUN_TEST(test_draw_rect_thick_and_full_fill);
    RUN_TEST(test_round_rect_draw_and_fill_no_gaps_and_clamp);
    RUN_TEST(test_fill_gradient_v_endpoints);
    RUN_TEST(test_draw_and_fill_circle_including_small_radii);
    RUN_TEST(test_triangle_draw_and_fill_including_degenerate);
    RUN_TEST(test_draw_bitmap_1bpp_opaque_transparent_and_clip);
}