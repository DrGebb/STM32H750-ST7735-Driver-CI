/**
 * @file    test_main.c
 * @brief   Unity 2.5.0 test runner for ST7735 driver, gfx, draw and ui suites.
 */

#include "unity.h"
#include "mock_st7735_io.h"

/* Shared mock instance (~53 KB BSS; reset before every test in setUp()) */
mock_st7735_io_t g_mock_io;

/* Suite runners defined in test_*.c */
extern void run_test_st7735(void);
extern void run_test_st7735_gfx(void);
extern void run_test_st7735_draw(void);
extern void run_test_st7735_ui(void);

/* Called by Unity RUN_TEST() before every test function */
void setUp(void)
{
    mock_st7735_io_reset(&g_mock_io);
}

/* Called by Unity RUN_TEST() after every test function */
void tearDown(void)
{
    /* Nothing to release */
}

int main(void)
{
    UNITY_BEGIN();

    run_test_st7735();
    run_test_st7735_gfx();
    run_test_st7735_draw();
    run_test_st7735_ui();

    return UNITY_END();
}