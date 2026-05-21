/**
 * @file rgbw_driver.h
 * @brief Driver for the multi-channel PWM LED RGBW controller.
 */

#ifndef RGBW_DRIVER_H_
#define RGBW_DRIVER_H_

#include "i2c_api.h"
#include <stdbool.h>

/** @brief Base bits 7:3 of the 7-bit slave address (0b01111) */
#define RGBW_SLAVE_ADDR_BASE    (0x0FU)

/** @brief Total hardware channels supported by the device */
#define RGBW_TOTAL_CHANNELS     (4U)

/** @brief Address pin configuration options determining bits 2:1 */
typedef enum {
    RGBW_AD_GND = 0x00U, /**< AD connected to GND (00) */
    RGBW_AD_SCL = 0x01U, /**< AD connected to SCL (01) */
    RGBW_AD_SDA = 0x02U, /**< AD connected to SDA (10) */
    RGBW_AD_VCC = 0x03U  /**< AD connected to VCC (11) */
} RGBW_AdPin_t;

/** @brief Available LED channels mapping to target physical outputs */
typedef enum {
    RGBW_CHANNEL_D1 = 0x00U, /**< Channel 1 (Red)   */
    RGBW_CHANNEL_D2 = 0x01U, /**< Channel 2 (Green) */
    RGBW_CHANNEL_D3 = 0x02U, /**< Channel 3 (Blue)  */
    RGBW_CHANNEL_D4 = 0x03U  /**< Channel 4 (White) */
} RGBW_Channel_t;

/** @brief LED current limitation settings (Bits 2:1 of Control Register) */
typedef enum {
    RGBW_CURRENT_IMAX   = 0x00U, /**< Full IMAX current */
    RGBW_CURRENT_IMAX_2 = 0x01U, /**< IMAX / 2 current  */
    RGBW_CURRENT_IMAX_3 = 0x02U, /**< IMAX / 3 current  */
    RGBW_CURRENT_IMAX_4 = 0x03U  /**< IMAX / 4 current  */
} RGBW_Current_t;

/** @brief Output fixed PWM operating frequency options */
typedef enum {
    RGBW_PWM_FREQ_3KHZ  = 0x00U, /**< 3 kHz output frequency  */
    RGBW_PWM_FREQ_22KHZ = 0x01U  /**< 22 kHz output frequency */
} RGBW_OutFreq_t;

/** @brief Device handle structure containing runtime tracking details */
typedef struct {
    I2C_Ch_t i2c_ch;       /**< Microcontroller I2C peripheral channel */
    uint8_t  slave_addr;   /**< Calculated 7-bit device address        */
} RGBW_Device_t;

/**
 * @brief Dynamic calculation of the 7-bit I2C address based on hardware AD pin.
 * @param[in] ad_pin Hardware configuration layout of the AD pin.
 * @return Calculated 7-bit slave address byte.
 */
static inline uint8_t RGBW_CalculateAddress(const RGBW_AdPin_t ad_pin) {
    return (uint8_t)((RGBW_SLAVE_ADDR_BASE << 2U) | (uint8_t)ad_pin);
}

/**
 * @brief Driver initialization: prepares the IC state, applies default resets and turns off all outputs.
 * @param[out] dev Pointer to device configuration instance handle.
 * @param[in]  i2c_ch Target microcontroller I2C channel instance.
 * @param[in]  ad_pin Target hardware address pin tie connection.
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_Init(RGBW_Device_t *const dev, const I2C_Ch_t i2c_ch, const RGBW_AdPin_t ad_pin);

/**
 * @brief Configures duty cycle value for an individual hardware channel.
 * @note Requires call to RGBW_UpdateRegisters to latch data onto the output channels.
 * @param[in] dev Pointer to active device handle.
 * @param[in] channel Selected LED channel (D1 to D4).
 * @param[in] brightness 8-bit duty value (0 - 255).
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_SetBrightness(const RGBW_Device_t *const dev, const RGBW_Channel_t channel, const uint8_t brightness);

/**
 * @brief Sets functional configuration status and current boundary scales for a specific output.
 * @note Requires call to RGBW_UpdateRegisters to commit updates.
 * @param[in] dev Pointer to active device handle.
 * @param[in] channel Selected LED channel (D1 to D4).
 * @param[in] enable State target (true = ON, false = OFF).
 * @param[in] current Maximum allowed output current selection multiplier.
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_SetChannelState(const RGBW_Device_t *const dev, const RGBW_Channel_t channel, const bool enable, const RGBW_Current_t current);

/**
 * @brief Sets RGB absolute color space targets across channels D1, D2 and D3 concurrently.
 * @param[in] dev Pointer to active device handle.
 * @param[in] r Red component duty cycle scale (0-255).
 * @param[in] g Green component duty cycle scale (0-255).
 * @param[in] b Blue component duty cycle scale (0-255).
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_SetColorRGB(const RGBW_Device_t *const dev, const uint8_t r, const uint8_t g, const uint8_t b);

/**
 * @brief Direct Software global power control toggle.
 * @param[in] dev Pointer to active device handle.
 * @param[in] shutdown_all Global state target (true = Shutdown all LEDs, false = Normal operational mode).
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_SetGlobalState(const RGBW_Device_t *const dev, const bool shutdown_all);

/**
 * @brief Selects a fixed global PWM operating frequency for all output channels.
 * @param[in] dev Pointer to active device handle.
 * @param[in] freq Targeted fixed base operational frequency.
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_SetFrequency(const RGBW_Device_t *const dev, const RGBW_OutFreq_t freq);

/**
 * @brief Latches all cached/temporary data from internal shadows into the functional driver registers.
 * @param[in] dev Pointer to active device handle.
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_UpdateRegisters(const RGBW_Device_t *const dev);

/**
 * @brief Forces full physical operational hardware register resets to defaults inside the target chip.
 * @param[in] dev Pointer to active device handle.
 * @return I2C_Error_t Communication execution status.
 */
I2C_Error_t RGBW_Reset(const RGBW_Device_t *const dev);

#endif /* RGBW_DRIVER_H_ */