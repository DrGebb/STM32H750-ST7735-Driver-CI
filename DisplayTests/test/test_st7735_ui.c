/**
 * @file    test_st7735_ui.c
 * @brief   Unity 2.5.0 unit tests for mini-UI widgets (drivers/gfx/st7735_ui).
 */

#include "unity.h"
#include "mock_st7735_io.h"
#include "st7735_ui.h"

#define TEST_SENTINEL  0x3333U
#define TEST_BG        0x0000U
#define TEST_FG        0xFFFFU
#define TEST_CARD      0x1082U
#define TEST_BORDER    0x4208U
#define TEST_TRACK     0x2104U
#define TEST_FILL      0x07E0U
#define TEST_OFF       0x7BEFU
#define TEST_ACCENT    0x07FFU

extern mock_st7735_io_t g_mock_io;

static st7735_t    s_dev;
static st7735_io_t s_io;

/* Solid 4x4 block font ('A'..'C') for unambiguous pixel-level layout checks */
static const uint16_t s_block_data[3U * 4U] =
{
    0xF000U, 0xF000U, 0xF000U, 0xF000U,
    0xF000U, 0xF000U, 0xF000U, 0xF000U,
    0xF000U, 0xF000U, 0xF000U, 0xF000U
};

static const st7735_font_t s_block_font =
{
    .width      = 4U,
    .height     = 4U,
    .first_char = 'A',
    .char_count = 3U,
    .data       = s_block_data
};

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
/* Text Alignment, Header, Panel & Badge Tests                                */
/* -------------------------------------------------------------------------- */
static void test_text_aligned_positions(void)
{
    const st7735_rect_t r = { 10U, 10U, 40U, 10U };
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_ui_draw_text_aligned(&s_dev, r, NULL,
                                                      &s_block_font,
                                                      TEST_FG, TEST_BG,
                                                      ST7735_ALIGN_LEFT, true));

    /* Left, fill_bg = false leaves corner sentinel intact */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_text_aligned(&s_dev, r, "AB",
                                                      &s_block_font,
                                                      TEST_FG, TEST_BG,
                                                      ST7735_ALIGN_LEFT, false));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 10U, 13U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 17U, 16U));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 18U, 13U));

    /* Center: tw=8 -> tx=10+(40-8)/2=26 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_text_aligned(&s_dev, r, "AB",
                                                      &s_block_font,
                                                      TEST_FG, TEST_BG,
                                                      ST7735_ALIGN_CENTER, true));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 25U, 13U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 26U, 13U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 33U, 16U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 34U, 13U));

    /* Right: tx=10+40-8=42 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_text_aligned(&s_dev, r, "AB",
                                                      &s_block_font,
                                                      TEST_FG, TEST_BG,
                                                      ST7735_ALIGN_RIGHT, true));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 41U, 13U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 42U, 13U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 49U, 16U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_header_panel_and_badge(void)
{
    setup_screen();

    /* Header validation */
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_header(&s_dev, 1U, "AB", NULL,
                                                &s_block_font, TEST_FG,
                                                TEST_CARD, TEST_ACCENT));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_header(&s_dev, 81U, "AB", NULL,
                                                &s_block_font, TEST_FG,
                                                TEST_CARD, TEST_ACCENT));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_header(&s_dev, 12U, "AB", "BC",
                                                &s_block_font, TEST_FG,
                                                TEST_CARD, TEST_ACCENT));
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 0U, 11U));
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 159U, 11U));
    TEST_ASSERT_EQUAL_HEX16(TEST_CARD,
                            mock_st7735_fb_get(&g_mock_io, 80U, 0U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 4U, 3U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 148U, 3U));

    /* Panel with border */
    const st7735_rect_t card = { 10U, 20U, 30U, 16U };
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_panel(&s_dev, card, 4U,
                                               TEST_CARD, TEST_BORDER));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 10U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BORDER,
                            mock_st7735_fb_get(&g_mock_io, 25U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_CARD,
                            mock_st7735_fb_get(&g_mock_io, 25U, 28U));

    /* Badge: tw=8, bw=14, bh=8, r=4 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_badge(&s_dev, 50U, 20U, 3U, 2U, "AB",
                                               &s_block_font,
                                               TEST_FG, TEST_ACCENT));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 50U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 51U, 24U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG,
                            mock_st7735_fb_get(&g_mock_io, 53U, 22U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

/* -------------------------------------------------------------------------- */
/* Progress Bar, Slider & Toggle Tests                                        */
/* -------------------------------------------------------------------------- */
static void test_progress_bar_values_clamp_and_noborder(void)
{
    const st7735_rect_t bar = { 10U, 10U, 22U, 10U };  /* inner w = 20 */
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_progress_bar(&s_dev, bar, 10U, 0U,
                                                      TEST_FILL, TEST_TRACK,
                                                      TEST_BORDER, true));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_progress_bar(&s_dev, bar, 50U, 100U,
                                                      TEST_FILL, TEST_TRACK,
                                                      TEST_BORDER, true));
    TEST_ASSERT_EQUAL_HEX16(TEST_BORDER,
                            mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 11U, 14U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 20U, 14U));
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 21U, 14U));
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 30U, 14U));

    /* draw_border=false must leave border untouched; value > max clamps to 100% */
    g_mock_io.fb[10][10] = TEST_SENTINEL;
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_progress_bar(&s_dev, bar, 200U, 100U,
                                                      TEST_FILL, TEST_TRACK,
                                                      TEST_BORDER, false));
    TEST_ASSERT_EQUAL_HEX16(TEST_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 30U, 14U));

    /* 0% fills entire inner bar with track color */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_progress_bar(&s_dev, bar, 0U, 100U,
                                                      TEST_FILL, TEST_TRACK,
                                                      TEST_BORDER, false));
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 11U, 14U));
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 30U, 14U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_slider_h_knob_positions_and_validation(void)
{
    const st7735_rect_t sld = { 10U, 20U, 50U, 12U };  /* knob_cx: 15..54, cy=25 */
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_slider_h(&s_dev, sld, 0U, 0U,
                                                  TEST_ACCENT, TEST_TRACK,
                                                  TEST_FG, TEST_BG));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_slider_h(&s_dev, sld, 0U, 100U,
                                                  TEST_ACCENT, TEST_TRACK,
                                                  TEST_FG, TEST_BG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 15U, 25U));
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 54U, 25U));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_slider_h(&s_dev, sld, 100U, 100U,
                                                  TEST_ACCENT, TEST_TRACK,
                                                  TEST_FG, TEST_BG));
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 15U, 25U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 54U, 25U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_toggle_off_and_on(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_toggle(&s_dev, 10U, 10U, 7U, 12U,
                                                false, TEST_FILL, TEST_OFF,
                                                TEST_FG));

    /* OFF: cx = 10 + 4 + 2 = 16, cy = 15 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_toggle(&s_dev, 10U, 10U, 30U, 12U,
                                                false, TEST_FILL, TEST_OFF,
                                                TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 16U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_OFF, mock_st7735_fb_get(&g_mock_io, 33U, 15U));

    /* ON: cx = 10 + 30 - 1 - 4 - 2 = 33, cy = 15 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_toggle(&s_dev, 10U, 10U, 30U, 12U,
                                                true, TEST_FILL, TEST_OFF,
                                                TEST_FG));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL, mock_st7735_fb_get(&g_mock_io, 16U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG, mock_st7735_fb_get(&g_mock_io, 33U, 15U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

/* -------------------------------------------------------------------------- */
/* Bar Chart & Sparkline Tests                                                */
/* -------------------------------------------------------------------------- */
static void test_bar_chart_scaling_and_validation(void)
{
    const st7735_rect_t chart = { 10U, 10U, 26U, 20U };  /* 3 bars, gap=4 -> bar_w=6 */
    const uint16_t vals[3] = { 0U, 50U, 150U };
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_ui_draw_bar_chart(&s_dev, chart, NULL, 3U,
                                                   100U, 4U, TEST_FILL,
                                                   TEST_TRACK, TEST_BG));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_bar_chart(&s_dev, chart, vals, 3U,
                                                   100U, 20U, TEST_FILL,
                                                   TEST_TRACK, TEST_BG));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_bar_chart(&s_dev, chart, vals, 3U,
                                                   100U, 4U, TEST_FILL,
                                                   TEST_TRACK, TEST_BG));
    /* Bar 0 (0%): full track */
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 12U, 29U));
    /* Gap between bar 0 and bar 1 */
    TEST_ASSERT_EQUAL_HEX16(TEST_BG, mock_st7735_fb_get(&g_mock_io, 17U, 29U));
    /* Bar 1 (50%): rows 10..19 track, 20..29 fill */
    TEST_ASSERT_EQUAL_HEX16(TEST_TRACK,
                            mock_st7735_fb_get(&g_mock_io, 22U, 19U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 22U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 22U, 29U));
    /* Bar 2 (150% clamped to 100%): full bar */
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 32U, 10U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FILL,
                            mock_st7735_fb_get(&g_mock_io, 32U, 29U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

static void test_sparkline_scaling_grid_and_validation(void)
{
    const st7735_rect_t sp = { 10U, 10U, 22U, 12U };
    const int32_t vals[3] = { -200, 0, 200 };
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_ui_draw_sparkline(&s_dev, sp, NULL, 3U,
                                                   -100, 100, TEST_ACCENT,
                                                   TEST_BG, TEST_BORDER, true));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_sparkline(&s_dev, sp, vals, 1U,
                                                   -100, 100, TEST_ACCENT,
                                                   TEST_BG, TEST_BORDER, true));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_ui_draw_sparkline(&s_dev, sp, vals, 3U,
                                                   100, 100, TEST_ACCENT,
                                                   TEST_BG, TEST_BORDER, true));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_ui_draw_sparkline(&s_dev, sp, vals, 3U,
                                                   -100, 100, TEST_ACCENT,
                                                   TEST_BG, TEST_BORDER, true));
    /* Grid outer frame */
    TEST_ASSERT_EQUAL_HEX16(TEST_BORDER,
                            mock_st7735_fb_get(&g_mock_io, 10U, 10U));
    /* Clamped min (-100), mid (0), clamped max (+100) inside inner 20x10 area */
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 11U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 20U, 16U));
    TEST_ASSERT_EQUAL_HEX16(TEST_ACCENT,
                            mock_st7735_fb_get(&g_mock_io, 30U, 11U));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

/* -------------------------------------------------------------------------- */
/* Test Suite Runner                                                          */
/* -------------------------------------------------------------------------- */
void run_test_st7735_ui(void)
{
    RUN_TEST(test_text_aligned_positions);
    RUN_TEST(test_header_panel_and_badge);
    RUN_TEST(test_progress_bar_values_clamp_and_noborder);
    RUN_TEST(test_slider_h_knob_positions_and_validation);
    RUN_TEST(test_toggle_off_and_on);
    RUN_TEST(test_bar_chart_scaling_and_validation);
    RUN_TEST(test_sparkline_scaling_grid_and_validation);
}