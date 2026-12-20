#include "RTE_Components.h"
#include "cmsis_armclang.h"
#include CMSIS_device_header
#include "cmsis_os2.h"
#include "st7735_gfx.h"

extern osThreadId_t display_task_start();

__NO_RETURN void app_main(void) {

    osKernelInitialize();
    display_task_start();
    osKernelStart();

    for (;;) {
    }

    
}
