/**
 * @file rgbw_driver.c
 * @brief Implementation of RGBW LED Controller Driver.
 */

#include "rgbw_driver.h"
#include <stddef.h>

/* Register Map Declarations */
#define RGBW_REG_SHUTDOWN       (0x00U)
#define RGBW_REG_PWM_BASE       (0x05U)
#define RGBW_REG_UPDATE         (0x25U)
#define RGBW_REG_LED_CTRL_BASE  (0x2AU)
#define RGBW_REG_GLOBAL_CTRL    (0x4AU)
#define RGBW_REG_FREQ_SET       (0x4BU)
#define RGBW_REG_RESET          (0x4FU)

/* Bitmask definitions */
#define RGBW_MASK_SW_SHUTDOWN_NORMAL (0x01U)
#define RGBW_MASK_SW_SHUTDOWN_MODE   (0x00U)
#define RGBW_MASK_LED_ON             (0x01U)
#define RGBW_MASK_LED_OFF            (0x00U)
#define RGBW_MASK_GLOBAL_SHUTDOWN    (0x01U)
#define RGBW_MASK_GLOBAL_NORMAL      (0x00U)

/**
 * @brief Low-level helper to write data to a specific device register.
 * Implements immediate fault-abort mechanism propagating error statuses upwards.
 */
static I2C_Error_t RGBW_WriteRegister(const RGBW_Device_t *const dev, const uint8_t reg_addr, const uint8_t value) {
    I2C_Error_t status;
    uint8_t tx_buffer[2U];

    tx_buffer[0U] = reg_addr;
    tx_buffer[1U] = value;

    status = I2C_Start(dev->i2c_ch, dev->slave_addr, I2C_DIR_WRITE);
    if (status != I2C_ERR_SUCCESS) {
        return status;
    }

    status = I2C_Write(dev->i2c_ch, tx_buffer, 2U);
    if (status != I2C_ERR_SUCCESS) {
        (void)I2C_Stop(dev->i2c_ch); /* Attempt cleanup, ignore nested error */
        return status;
    }

    return I2C_Stop(dev->i2c_ch);
}

I2C_Error_t RGBW_Init(RGBW_Device_t *const dev, const I2C_Ch_t i2c_ch, const RGBW_AdPin_t ad_pin) {
    I2C_Error_t status;
    
    if (dev == NULL) {
        return I2C_ERR_BAD_PARAMS;
    }

    dev->i2c_ch = i2c_ch;
    dev->slave_addr = RGBW_CalculateAddress(ad_pin);

    /* 1. Force hardware registers reset to initial default state */
    status = RGBW_Reset(dev);
    if (status != I2C_ERR_SUCCESS) { return status; }

    /* 2. Turn off all channels individually at startup */
    for (uint8_t i = 0U; i < RGBW_TOTAL_CHANNELS; ++i) {
        status = RGBW_SetChannelState(dev, (RGBW_Channel_t)i, false, RGBW_CURRENT_IMAX);
        if (status != I2C_ERR_SUCCESS) { return status; }
    }
    
    /* Apply state to device */
    status = RGBW_UpdateRegisters(dev);
    if (status != I2C_ERR_SUCCESS) { return status; }

    /* 3. Bring the chip out of software shutdown to a ready state */
    status = RGBW_WriteRegister(dev, RGBW_REG_SHUTDOWN, RGBW_MASK_SW_SHUTDOWN_NORMAL);
    if (status != I2C_ERR_SUCCESS) { return status; }

    /* 4. Configure global tracking status to normal operation mode */
    return RGBW_WriteRegister(dev, RGBW_REG_GLOBAL_CTRL, RGBW_MASK_GLOBAL_NORMAL);
}

I2C_Error_t RGBW_SetBrightness(const RGBW_Device_t *const dev, const RGBW_Channel_t channel, const uint8_t brightness) {
    if ((dev == NULL) || ((uint8_t)channel >= RGBW_TOTAL_CHANNELS)) {
        return I2C_ERR_BAD_PARAMS;
    }
    const uint8_t reg_target = (uint8_t)(RGBW_REG_PWM_BASE + (uint8_t)channel);
    return RGBW_WriteRegister(dev, reg_target, brightness);
}

I2C_Error_t RGBW_SetChannelState(const RGBW_Device_t *const dev, const RGBW_Channel_t channel, const bool enable, const RGBW_Current_t current) {
    if ((dev == NULL) || ((uint8_t)channel >= RGBW_TOTAL_CHANNELS)) {
        return I2C_ERR_BAD_PARAMS;
    }

    const uint8_t reg_target = (uint8_t)(RGBW_REG_LED_CTRL_BASE + (uint8_t)channel);
    uint8_t reg_value = 0x00U;

    if (enable) {
        reg_value |= RGBW_MASK_LED_ON;
    } else {
        reg_value |= RGBW_MASK_LED_OFF;
    }

    reg_value |= (uint8_t)((uint8_t)current << 1U);

    return RGBW_WriteRegister(dev, reg_target, reg_value);
}

I2C_Error_t RGBW_SetColorRGB(const RGBW_Device_t *const dev, const uint8_t r, const uint8_t g, const uint8_t b) {
    I2C_Error_t status;

    if (dev == NULL) {
        return I2C_ERR_BAD_PARAMS;
    }

    /* Assign explicit RGB spectrum mappings to discrete channels D1, D2 and D3 */
    status = RGBW_SetBrightness(dev, RGBW_CHANNEL_D1, r);
    if (status != I2C_ERR_SUCCESS) { return status; }

    status = RGBW_SetBrightness(dev, RGBW_CHANNEL_D2, g);
    if (status != I2C_ERR_SUCCESS) { return status; }

    status = RGBW_SetBrightness(dev, RGBW_CHANNEL_D3, b);
    if (status != I2C_ERR_SUCCESS) { return status; }

    /* Latch color registers downstream instantly */
    return RGBW_UpdateRegisters(dev);
}

I2C_Error_t RGBW_SetGlobalState(const RGBW_Device_t *const dev, const bool shutdown_all) {
    if (dev == NULL) {
        return I2C_ERR_BAD_PARAMS;
    }
    const uint8_t value = shutdown_all ? RGBW_MASK_GLOBAL_SHUTDOWN : RGBW_MASK_GLOBAL_NORMAL;
    return RGBW_WriteRegister(dev, RGBW_REG_GLOBAL_CTRL, value);
}

I2C_Error_t RGBW_SetFrequency(const RGBW_Device_t *const dev, const RGBW_OutFreq_t freq) {
    if (dev == NULL) {
        return I2C_ERR_BAD_PARAMS;
    }
    return RGBW_WriteRegister(dev, RGBW_REG_FREQ_SET, (uint8_t)freq);
}

I2C_Error_t RGBW_UpdateRegisters(const RGBW_Device_t *const dev) {
    if (dev == NULL) {
        return I2C_ERR_BAD_PARAMS;
    }
    /* Latch temporary values down to operational registers by writing 0x00 to Update Register */
    return RGBW_WriteRegister(dev, RGBW_REG_UPDATE, 0x00U);
}

I2C_Error_t RGBW_Reset(const RGBW_Device_t *const dev) {
    if (dev == NULL) {
        return I2C_ERR_BAD_PARAMS;
    }
    /* Command an internal register reset sequence inside the device */
    return RGBW_WriteRegister(dev, RGBW_REG_RESET, 0x00U);
}