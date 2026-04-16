#ifndef SCH1_UTIL_H
#define SCH1_UTIL_H

#include "sch1.h"
#include <stdint.h>

uint8_t CRC8(uint64_t SPIframe);
bool SCH1_check_48bit_frame_error(uint64_t *data, int size);
bool SCH1_isValidFilterFreq(uint32_t Freq);
bool SCH1_isValidAccSens(uint32_t Sens);
bool SCH1_isValidDecimation(uint32_t Decimation);
bool SCH1_isValidSampleRate(uint32_t Freq);
bool SCH1_isValidRateSens(uint32_t Sens);
bool SCH1_verifyStatus(SCH1_status_t *Status);
uint32_t SCH1_convertFilterToBitfield(uint32_t Freq);
uint32_t SCH1_convertRateSensToBitfield(uint32_t Sens);
uint32_t SCH1_convertDecimationToBitfield(uint32_t Decimation);
uint32_t SCH1_convertAccSensToBitfield(uint32_t Sens);
void SCH1_convert_data(SCH1_raw_data_t *data_in, SCH1_result_t *data_out,
                       SCH1_sensitivity_t *sensitivity);

#endif
