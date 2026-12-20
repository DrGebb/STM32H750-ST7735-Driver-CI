/**
 * @file    test_st7735_gfx.c
 * @brief   Unity 2.5.0 unit tests for text & number layer (drivers/gfx/st7735_gfx).
 */

#include "unity.h"
#include "mock_st7735_io.h"
#include "st7735_gfx.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#define TEST_BG_SENTINEL  0x1111U
#define TEST_FG_COLOR     0xFFFFU
#define TEST_BG_COLOR     0x0000U

extern mock_st7735_io_t g_mock_io;

static st7735_t    s_dev;
static st7735_io_t s_io;

/* Tiny 4x4 font covering only 'A'..'C' (no space -> tests fallback to index 0) */
static const uint16_t s_mini_data[3U * 4U] =
{
    /* 'A': asymmetric L-pattern */
    0xF000U,  /* #### */
    0x8000U,  /* #... */
    0x8000U,  /* #... */
    0x9000U,  /* #..# */
    /* 'B' */
    0xE000U, 0xA000U, 0xE000U, 0xE000U,
    /* 'C' */
    0xF000U, 0x8000U, 0x8000U, 0xF000U
};

static const st7735_font_t s_mini_font =
{
    .width      = 4U,
    .height     = 4U,
    .first_char = 'A',
    .char_count = 3U,
    .data       = s_mini_data
};

/* 7x2 barcode font covering all printable ASCII 0x20..0x7E.
 * Row 0 stores 7-bit ASCII code in bits 15..9; row 1 is solid marker (0xFE00). */
static uint16_t s_barcode_data[95U * 2U];
static st7735_font_t s_barcode_font;

/* 12x12 = 144 px glyph (> 128 px chunk) to verify multi-chunk flushing */
static const uint16_t s_big_data[12U] =
{
    0xFFF0U, 0x8010U, 0x8010U, 0x8010U,
    0x8010U, 0x8FF0U, 0x8010U, 0x8010U,
    0x8010U, 0x8010U, 0x8010U, 0xFFF0U
};

static const st7735_font_t s_big_font =
{
    .width      = 12U,
    .height     = 12U,
    .first_char = 'X',
    .char_count = 1U,
    .data       = s_big_data
};

static void init_barcode_font(void)
{
    for (uint32_t i = 0U; i < 95U; ++i)
    {
        const uint16_t code = (uint16_t)(0x20U + i);
        s_barcode_data[i * 2U]      = (uint16_t)(code << 9U);
        s_barcode_data[i * 2U + 1U] = 0xFE00U;
    }

    s_barcode_font.width      = 7U;
    s_barcode_font.height     = 2U;
    s_barcode_font.first_char = 0x20U;
    s_barcode_font.char_count = 95U;
    s_barcode_font.data       = s_barcode_data;
}

static void setup_screen(void)
{
    init_barcode_font();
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
    mock_st7735_fb_fill(&g_mock_io, TEST_BG_SENTINEL);
    g_mock_io.oob_pixel_writes = 0U;
}

static char decode_barcode_char(uint16_t x, uint16_t y, uint16_t fg)
{
    uint8_t code = 0U;
    for (uint16_t col = 0U; col < 7U; ++col)
    {
        code = (uint8_t)(code << 1U);
        if (mock_st7735_fb_get(&g_mock_io, (uint16_t)(x + col), y) == fg)
        {
            code |= 1U;
        }
    }
    return (char)code;
}

static void decode_barcode_str(uint16_t x, uint16_t y,
                               size_t len, uint16_t fg, char *out)
{
    for (size_t i = 0U; i < len; ++i)
    {
        out[i] = decode_barcode_char((uint16_t)(x + (uint16_t)(i * 7U)), y, fg);
    }
    out[len] = '\0';
}

/* -------------------------------------------------------------------------- */
/* Validation Tests                                                           */
/* -------------------------------------------------------------------------- */
static void test_gfx_rejects_null_and_bad_font(void)
{
    st7735_t uninit = { 0 };
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_gfx_draw_char(NULL, 0U, 0U, 'A',
                                               &s_mini_font, TEST_FG_COLOR,
                                               TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, 'A',
                                               NULL, TEST_FG_COLOR,
                                               TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NULL,
                          st7735_gfx_draw_string(&s_dev, 0U, 0U, NULL,
                                                 &s_mini_font, TEST_FG_COLOR,
                                                 TEST_BG_COLOR, false));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_NOT_INIT,
                          st7735_gfx_draw_string(&uninit, 0U, 0U, "A",
                                                 &s_mini_font, TEST_FG_COLOR,
                                                 TEST_BG_COLOR, false));

    st7735_font_t bad = s_mini_font;
    bad.width = 0U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, 'A', &bad,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    bad = s_mini_font;
    bad.width = 17U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, 'A', &bad,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    bad = s_mini_font;
    bad.height = 0U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, 'A', &bad,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    bad = s_mini_font;
    bad.char_count = 0U;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, 'A', &bad,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    bad = s_mini_font;
    bad.data = NULL;
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, 'A', &bad,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
}

/* -------------------------------------------------------------------------- */
/* Glyph Rendering Tests                                                      */
/* -------------------------------------------------------------------------- */
static void test_draw_char_opaque_exact_pixels(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_char(&s_dev, 10U, 20U, 'A',
                                               &s_mini_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);

    /* Row 0: #### */
    for (uint16_t c = 0U; c < 4U; ++c)
    {
        TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                                mock_st7735_fb_get(&g_mock_io,
                                                   (uint16_t)(10U + c), 20U));
    }
    /* Row 1: #... */
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 10U, 21U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 11U, 21U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 13U, 21U));
    /* Row 3: #..# */
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 10U, 23U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 11U, 23U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 13U, 23U));
    /* Surrounding pixels untouched */
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 9U, 20U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 14U, 23U));
}

static void test_draw_char_transp_preserves_background(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_char_transp(&s_dev, 10U, 20U, 'A',
                                                      &s_mini_font,
                                                      TEST_FG_COLOR));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);

    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 10U, 21U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 11U, 21U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 12U, 23U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 13U, 23U));
}

static void test_draw_char_multichunk_12x12(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_char(&s_dev, 4U, 4U, 'X',
                                               &s_big_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);

    /* Top border (row 0), middle bar (row 5), bottom border (row 11) */
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 4U, 4U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 15U, 4U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 5U, 5U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 10U, 9U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 4U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 15U, 15U));
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 16U, 15U));
}

static void test_draw_char_out_of_range_and_fallback(void)
{
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_OUT_OF_RANGE,
                          st7735_gfx_draw_char(&s_dev, 158U, 0U, 'A',
                                               &s_mini_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);

    /* Barcode font contains ' ' (0x20) -> non-ASCII/control falls back to ' ' */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_char(&s_dev, 0U, 0U, (char)0x01,
                                               &s_barcode_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_char(&s_dev, 7U, 0U, (char)0xFF,
                                               &s_barcode_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_UINT8(' ', (uint8_t)decode_barcode_char(0U, 0U, TEST_FG_COLOR));
    TEST_ASSERT_EQUAL_UINT8(' ', (uint8_t)decode_barcode_char(7U, 0U, TEST_FG_COLOR));

    /* Mini font lacks ' ' -> out-of-range glyph falls back to index 0 ('A') */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_char(&s_dev, 20U, 20U, 'Z',
                                               &s_mini_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_HEX16(TEST_FG_COLOR,
                            mock_st7735_fb_get(&g_mock_io, 23U, 23U));
}

/* -------------------------------------------------------------------------- */
/* String Layout & Wrap Tests                                                 */
/* -------------------------------------------------------------------------- */
static void test_draw_string_newline_cr_and_wrap(void)
{
    char out[16];
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_string(&s_dev, 10U, 10U, "AB\r\nC",
                                                 &s_barcode_font,
                                                 TEST_FG_COLOR, TEST_BG_COLOR,
                                                 false));
    decode_barcode_str(10U, 10U, 2U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("AB", out);
    decode_barcode_str(10U, 12U, 1U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("C", out);

    /* Wrap = false clips remaining characters on line */
    mock_st7735_fb_fill(&g_mock_io, TEST_BG_SENTINEL);
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_string(&s_dev, 146U, 0U, "ABCDE",
                                                 &s_barcode_font,
                                                 TEST_FG_COLOR, TEST_BG_COLOR,
                                                 false));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
    decode_barcode_str(146U, 0U, 2U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("AB", out);
    TEST_ASSERT_EQUAL_HEX16(TEST_BG_SENTINEL,
                            mock_st7735_fb_get(&g_mock_io, 146U, 2U));

    /* Wrap = true continues at start X on next line */
    mock_st7735_fb_fill(&g_mock_io, TEST_BG_SENTINEL);
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_string(&s_dev, 146U, 0U, "ABCD",
                                                 &s_barcode_font,
                                                 TEST_FG_COLOR, TEST_BG_COLOR,
                                                 true));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
    decode_barcode_str(146U, 0U, 2U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("AB", out);
    decode_barcode_str(146U, 2U, 2U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("CD", out);

    /* No room even for 1 glyph horizontally: must exit cleanly (no hang) */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_string(&s_dev, 158U, 0U, "AB",
                                                 &s_barcode_font,
                                                 TEST_FG_COLOR, TEST_BG_COLOR,
                                                 true));
    TEST_ASSERT_EQUAL_UINT32(0U, g_mock_io.oob_pixel_writes);
}

/* -------------------------------------------------------------------------- */
/* Numeric Formatting Tests (no sprintf)                                      */
/* -------------------------------------------------------------------------- */
static void test_draw_uint_formatting(void)
{
    char out[16];
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_uint(&s_dev, 0U, 0U, 0U, 0U,
                                               &s_barcode_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 0U, 1U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("0", out);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_uint(&s_dev, 0U, 4U, 42U, 5U,
                                               &s_barcode_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 4U, 5U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("00042", out);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_uint(&s_dev, 0U, 8U, UINT32_MAX, 0U,
                                               &s_barcode_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 8U, 10U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("4294967295", out);

    /* min_digits > 10 clamped to 10 */
    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_uint(&s_dev, 0U, 12U, 7U, 15U,
                                               &s_barcode_font,
                                               TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 12U, 10U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("0000000007", out);
}

static void test_draw_int_formatting_including_int32_min(void)
{
    char out[16];
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_int(&s_dev, 0U, 0U, -987,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 0U, 4U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("-987", out);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_int(&s_dev, 0U, 4U, INT32_MIN,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 4U, 11U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("-2147483648", out);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_int(&s_dev, 0U, 8U, INT32_MAX,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 8U, 10U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("2147483647", out);
}

static void test_draw_hex_formatting(void)
{
    char out[16];
    setup_screen();

    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_hex(&s_dev, 0U, 0U, 1U, 0U, true,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    TEST_ASSERT_EQUAL_INT(ST7735_ERR_PARAM,
                          st7735_gfx_draw_hex(&s_dev, 0U, 0U, 1U, 9U, true,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_hex(&s_dev, 0U, 0U, 0x1A2BU, 4U, true,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 0U, 6U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("0x1A2B", out);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_hex(&s_dev, 0U, 4U, 0x0FU, 4U, false,
                                              &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 4U, 4U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("000F", out);

    TEST_ASSERT_EQUAL_INT(ST7735_OK,
                          st7735_gfx_draw_hex(&s_dev, 0U, 8U, 0xDEADBEEFU,
                                              8U, true, &s_barcode_font,
                                              TEST_FG_COLOR, TEST_BG_COLOR));
    decode_barcode_str(0U, 8U, 10U, TEST_FG_COLOR, out);
    TEST_ASSERT_EQUAL_STRING("0xDEADBEEF", out);
}

static void test_text_width_helper(void)
{
    init_barcode_font();

    TEST_ASSERT_EQUAL_UINT16(0U, st7735_gfx_text_width(NULL, &s_barcode_font));
    TEST_ASSERT_EQUAL_UINT16(0U, st7735_gfx_text_width("ABC", NULL));
    TEST_ASSERT_EQUAL_UINT16(0U, st7735_gfx_text_width("", &s_barcode_font));
    TEST_ASSERT_EQUAL_UINT16(21U, st7735_gfx_text_width("ABC\nDEFGH",
                                                       &s_barcode_font));
    TEST_ASSERT_EQUAL_UINT16(14U, st7735_gfx_text_width("A\rB\r\nC",
                                                       &s_barcode_font));
}

/* -------------------------------------------------------------------------- */
/* Test Suite Runner                                                          */
/* -------------------------------------------------------------------------- */
void run_test_st7735_gfx(void)
{
    RUN_TEST(test_gfx_rejects_null_and_bad_font);
    RUN_TEST(test_draw_char_opaque_exact_pixels);
    RUN_TEST(test_draw_char_transp_preserves_background);
    RUN_TEST(test_draw_char_multichunk_12x12);
    RUN_TEST(test_draw_char_out_of_range_and_fallback);
    RUN_TEST(test_draw_string_newline_cr_and_wrap);
    RUN_TEST(test_draw_uint_formatting);
    RUN_TEST(test_draw_int_formatting_including_int32_min);
    RUN_TEST(test_draw_hex_formatting);
    RUN_TEST(test_text_width_helper);
}