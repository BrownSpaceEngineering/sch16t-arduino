#ifndef GYRO_HW_H
#define GYRO_HW_H

#include <stdint.h>

uint64_t spi48_send_request(uint64_t request);
void SCH1_reset();
void hw_delay(uint32_t ms);

#endif
