/**
 * @file i2c_stub.c
 * @brief Implementations of I2C transport layer stubs for integration.
 */

#include "i2c_api.h"
#include <stdio.h>

I2C_Error_t I2C_Init(const I2C_Ch_t i2c_ch, const I2C_Freq_t i2c_freq) {
    (void)i2c_ch;
    (void)i2c_freq;
    printf("[I2C STUB]: Bus Initialized (Channel: %d, Freq Mode: %d)\n", i2c_ch, i2c_freq);
    return I2C_ERR_SUCCESS;
}

I2C_Error_t I2C_Start(const I2C_Ch_t i2c_ch, const BYTE i2c_addr, const I2C_Dir_t direction) {
    (void)i2c_ch;
    printf("[I2C STUB]: START Condition generated on Ch %d for Slave: 0x%02X (%s)\n", 
           i2c_ch, i2c_addr, (direction == I2C_DIR_WRITE) ? "WRITE" : "READ");
    return I2C_ERR_SUCCESS;
}

I2C_Error_t I2C_Stop(const I2C_Ch_t i2c_ch) {
    (void)i2c_ch;
    printf("[I2C STUB]: STOP Condition generated on Ch %d\n", i2c_ch);
    return I2C_ERR_SUCCESS;
}

I2C_Error_t I2C_Read(const I2C_Ch_t i2c_ch, uint8_t* data_bytes, const uint16_t length) {
    (void)i2c_ch;
    (void)data_bytes;
    (void)length;
    return I2C_ERR_SUCCESS;
}

I2C_Error_t I2C_Write(const I2C_Ch_t i2c_ch, const uint8_t* data_bytes, const uint16_t length) {
    (void)i2c_ch;
    if (data_bytes == NULL || length == 0) {
        return I2C_ERR_BAD_PARAMS;
    }
    
    printf("[I2C STUB]: Data written to Ch %d -> ", i2c_ch);
    for (uint16_t i = 0; i < length; i++) {
        printf("0x%02X ", data_bytes[i]);
    }
    printf("\n");
    return I2C_ERR_SUCCESS;
}