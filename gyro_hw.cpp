#include "gyro_hw.h"
#include "pins.h"
#include <Arduino.h>
#include <SPI.h>

/**
 * @brief  Send 48bit request to SPI device, receive 48bit response
 * simultaneously (off-frame protocol).
 *
 * @param  request - 48 bit MOSI data
 *
 * @return received_data - 48 bit MISO data
 */
uint64_t spi48_send_request(uint64_t request) {
    byte buffer[6] = {request >> 40, request >> 32, request >> 24,
                      request >> 16, request >> 8,  request};
    // Send tx buffer and receive rx buffer simultaneously.
    digitalWrite(CS_PIN, LOW);
    SPI.transfer(buffer, 6);
    digitalWrite(CS_PIN, HIGH);

    uint64_t received_data =
        ((uint64_t)buffer[0] << 40) | ((uint64_t)buffer[1] << 32) |
        ((uint64_t)buffer[2] << 24) | ((uint64_t)buffer[3] << 16) |
        ((uint64_t)buffer[4] << 8) | ((uint64_t)buffer[5]);

    return received_data;
}

/**
 * @brief Resets SCH1 using EXTRESN pin.
 *
 * @note Resets SCH1 by setting EXTRESN pin low and high.
 *
 * @param None
 *
 * @return None
 */
void SCH1_reset() {
    digitalWrite(EXTRESN_PIN, LOW);
    delay(2);
    digitalWrite(EXTRESN_PIN, HIGH);
}

/**
 * @brief  Hardware delay function
 *
 * @params ms - Delay time in milliseconds
 *
 * @return None
 */
void hw_delay(uint32_t ms) { delay(ms); }
