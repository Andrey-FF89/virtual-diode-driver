/**
 * @file main.c
 * @brief Application Entry Point validating the RGBW Led Controller Driver.
 */

#include "i2c_api.h"
#include "rgbw_driver.h"
#include <stdio.h>

int main(void) {
    I2C_Error_t status;
    RGBW_Device_t led_controller;

    printf("Executing RGBW Driver Test Sequence\n");

    /* Initialize hardware I2C peripheral via provided peripheral driver */
    status = I2C_Init(I2C_CHO, I2C_FREQ_400_KHZ);
    if (status != I2C_ERR_SUCCESS) {
        printf("Fatal: Microcontroller I2C core initialization failed!\n");
        return (int)status;
    }

    /* Initialize RGBW chip with AD connected to GND (7-bit Address will be 0x3C) */
    status = RGBW_Init(&led_controller, I2C_CHO, RGBW_AD_GND);
    if (status != I2C_ERR_SUCCESS) {
        printf("Fatal: LED Driver Init step failed with error code: %d\n", status);
        return (int)status;
    }

    /* Step 1: Set mixed operational colors (Purple on RGB pins D1, D2, D3) */
    printf("\nConfiguring RGB Color Space (Purple illumination target)...\n");
    status = RGBW_SetColorRGB(&led_controller, 180U, 0U, 255U);
    if (status != I2C_ERR_SUCCESS) { return (int)status; }

    /* Step 2: Configure White (Channel D4) explicitly at half current threshold */
    printf("\nConfiguring Channel D4 state and brightness...\n");
    status = RGBW_SetBrightness(&led_controller, RGBW_CHANNEL_D4, 50U);
    if (status != I2C_ERR_SUCCESS) { return (int)status; }

    status = RGBW_SetChannelState(&led_controller, RGBW_CHANNEL_D4, true, RGBW_CURRENT_IMAX_2);
    if (status != I2C_ERR_SUCCESS) { return (int)status; }

    /* Flash temporary registers downstream to apply configuration changes to D4 */
    status = RGBW_UpdateRegisters(&led_controller);
    if (status != I2C_ERR_SUCCESS) { return (int)status; }

    printf("\nTest Sequence Completed Successfully Routine\n");
    return 0;
}