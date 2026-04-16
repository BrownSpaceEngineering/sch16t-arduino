#include "sch1.h"
#include "gyro_hw.h"
#include "sch1_util.h"

/**
 * @brief Sets filter values for the SCH1.
 *
 * @note Valid filter frequency values for all channels are: 13, 30, 68, 235,
 * 280, 370 [Hz]
 * @note Filter can be set to bypass mode with value SCH1_FILTER_BYPASS
 *
 * @param Freq_Rate12 - Filter for Rate_XYZ1 (interpolated) and Rate_XYZ2
 * (decimated) outputs.
 * @param Freq_Acc12  - Filter for Acc_XYZ1 (interpolated) and Acc_XYZ2
 * (decimated) outputs.
 * @param Freq_Acc3   - Filter for Acc_XYZ3 (interpolated) output.
 *
 * @return SCH1_OK = success
 *         SCH1_ERR_* = failure. Please see header file for error definitions.
 */
int SCH1_setFilters(uint32_t Freq_Rate12, uint32_t Freq_Acc12,
                    uint32_t Freq_Acc3) {
    uint32_t dataField;
    uint64_t responseFrame_Rate12;
    uint64_t requestFrame_Acc12;
    uint64_t responseFrame_Acc12;
    uint64_t requestFrame_Acc3;
    uint64_t responseFrame_Acc3;
    uint8_t CRCvalue;

    if (SCH1_isValidFilterFreq(Freq_Rate12) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidFilterFreq(Freq_Acc12) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidFilterFreq(Freq_Acc3) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }

    // Set filters for Rate_XYZ1 (interpolated) and Rate_XYZ2 (decimated)
    // outputs.
    uint64_t requestFrame_Rate12 = REQ_SET_FILT_RATE;
    dataField = SCH1_convertFilterToBitfield(Freq_Rate12);
    requestFrame_Rate12 |= dataField;
    requestFrame_Rate12 <<= 8;
    CRCvalue = CRC8(requestFrame_Rate12);
    requestFrame_Rate12 |= CRCvalue;
    spi48_send_request(requestFrame_Rate12);

    // Set filters for Acc_XYZ1 (interpolated) and Acc_XYZ2 (decimated) outputs.
    requestFrame_Acc12 = REQ_SET_FILT_ACC12;
    dataField = SCH1_convertFilterToBitfield(Freq_Acc12);
    requestFrame_Acc12 |= dataField;
    requestFrame_Acc12 <<= 8;
    CRCvalue = CRC8(requestFrame_Acc12);
    requestFrame_Acc12 |= CRCvalue;
    spi48_send_request(requestFrame_Acc12);

    // Set filters for Acc_XYZ3 (interpolated) output.
    requestFrame_Acc3 = REQ_SET_FILT_ACC3;
    dataField = SCH1_convertFilterToBitfield(Freq_Acc3);
    requestFrame_Acc3 |= dataField;
    requestFrame_Acc3 <<= 8;
    CRCvalue = CRC8(requestFrame_Acc3);
    requestFrame_Acc3 |= CRCvalue;
    spi48_send_request(requestFrame_Acc3);

    // Read back filter register contents.
    spi48_send_request(REQ_READ_FILT_RATE);
    responseFrame_Rate12 = spi48_send_request(REQ_READ_FILT_ACC12);
    responseFrame_Acc12 = spi48_send_request(REQ_READ_FILT_ACC3);
    responseFrame_Acc3 = spi48_send_request(REQ_READ_FILT_ACC3);

    // Check that return frame is not blank.
    if ((responseFrame_Rate12 == 0xFFFFFFFFFFFF) ||
        (responseFrame_Rate12 == 0x00))
        return SCH1_ERR_OTHER;
    if ((responseFrame_Acc12 == 0xFFFFFFFFFFFF) ||
        (responseFrame_Acc12 == 0x00))
        return SCH1_ERR_OTHER;
    if ((responseFrame_Acc3 == 0xFFFFFFFFFFFF) || (responseFrame_Acc3 == 0x00))
        return SCH1_ERR_OTHER;

    // Check that Source Address matches Target Address.
    if (((requestFrame_Rate12 & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Rate12 & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;
    if (((requestFrame_Acc12 & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Acc12 & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;
    if (((requestFrame_Acc3 & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Acc3 & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;

    // Check that read and written data match.
    if ((requestFrame_Rate12 & DATA_FIELD_MASK) !=
        (responseFrame_Rate12 & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;
    if ((requestFrame_Acc12 & DATA_FIELD_MASK) !=
        (responseFrame_Acc12 & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;
    if ((requestFrame_Acc3 & DATA_FIELD_MASK) !=
        (responseFrame_Acc3 & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;

    return SCH1_OK;
}

/**
 * @brief Sets Rate_XYZ1 & Rate_XYZ2 channel sensitivities and Rate_XYZ2 channel
 * decimation for the SCH1.
 *
 * @note Valid sensitivities for rate channels are: 1600, 3200, 6400 [LSB/dps]
 * @note Valid decimations for Rate_XYZ2 channel are: 2, 4, 8, 16, 32
 *
 * @param Sens_Rate1 - Sensitivity for Rate_XYZ1 (interpolated) output.
 * @param Sens_Rate2 - Sensitivity for Rate_XYZ2 (decimated) output.
 * @param Dec_Rate2  - Decimation for Rate_XYZ2 output (FPRIM / Dec_Rate2).
 *
 * @note Here the same decimation is used for all Rate_XYZ2 axis.
 *
 * @return SCH1_OK = success
 *         SCH1_ERR_* = failure. Please see header file for error definitions.
 */
int SCH1_setRateSensDec(uint16_t Sens_Rate1, uint16_t Sens_Rate2,
                        uint16_t Dec_Rate2) {
    uint32_t dataField;
    uint32_t bitField;
    uint64_t requestFrame_Rate_Ctrl;
    uint64_t responseFrame_Rate_Ctrl;
    uint8_t CRCvalue;

    if (SCH1_isValidRateSens(Sens_Rate1) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidRateSens(Sens_Rate2) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidDecimation(Dec_Rate2) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }

    // Set sensitivities for Rate_XYZ1 (interpolated) and Rate_XYZ2 (decimated)
    // outputs. Also set decimation for Rate_XYZ2.
    requestFrame_Rate_Ctrl = REQ_SET_RATE_CTRL;
    dataField = SCH1_convertRateSensToBitfield(Sens_Rate1);
    dataField <<= 3;
    bitField = SCH1_convertRateSensToBitfield(Sens_Rate2);
    dataField |= bitField;
    dataField <<= 3;
    bitField = SCH1_convertDecimationToBitfield(Dec_Rate2);
    dataField |= bitField;
    dataField <<= 3;
    dataField |= bitField;
    dataField <<= 3;
    dataField |= bitField;

    requestFrame_Rate_Ctrl |= dataField;
    requestFrame_Rate_Ctrl <<= 8;
    CRCvalue = CRC8(requestFrame_Rate_Ctrl);
    requestFrame_Rate_Ctrl |= CRCvalue;
    spi48_send_request(requestFrame_Rate_Ctrl);

    // Read back rate control register contents.
    spi48_send_request(REQ_READ_RATE_CTRL);
    responseFrame_Rate_Ctrl = spi48_send_request(REQ_READ_RATE_CTRL);

    // Check that return frame is not blank.
    if ((responseFrame_Rate_Ctrl == 0xFFFFFFFFFFFF) ||
        (responseFrame_Rate_Ctrl == 0x00))
        return SCH1_ERR_OTHER;

    // Check that Source Address matches Target Address.
    if (((requestFrame_Rate_Ctrl & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Rate_Ctrl & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;

    // Check that read and written data match.
    if ((requestFrame_Rate_Ctrl & DATA_FIELD_MASK) !=
        (responseFrame_Rate_Ctrl & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;

    return SCH1_OK;
}

/**
 * @brief Sets Acc_XYZ1/2/3 channel sensitivities and Acc_XYZ2 channel
 * decimation for the SCH1.
 *
 * @note Valid sensitivities for all Acc channels are: 3200, 6400, 12800, 25600
 * [LSB/m/s2]
 * @note Valid decimations for Acc_XYZ3 channel are: 2, 4, 8, 16, 32
 *
 * @param Sens_Acc1 - Sensitivity for Acc_XYZ1 (interpolated) output.
 * @param Sens_Acc2 - Sensitivity for Acc_XYZ2 (decimated) output.
 * @param Sens_Acc3 - Sensitivity for Acc_XYZ3 (interpolated) output.
 * @param Dec_Acc2  - Decimation for Acc_XYZ2 output (FPRIM / Dec_Acc2).
 *
 * @note Here the same decimation is used for all Acc_XYZ2 axis.
 *
 * @return SCH1_OK = success
 *         SCH1_ERR_* = failure. Please see header file for error definitions.
 */
int SCH1_setAccSensDec(uint16_t Sens_Acc1, uint16_t Sens_Acc2,
                       uint16_t Sens_Acc3, uint16_t Dec_Acc2) {
    uint32_t dataField;
    uint32_t bitField;
    uint64_t requestFrame_Acc12_Ctrl;
    uint64_t responseFrame_Acc12_Ctrl;
    uint64_t requestFrame_Acc3_Ctrl;
    uint64_t responseFrame_Acc3_Ctrl;
    uint8_t CRCvalue;

    if (SCH1_isValidAccSens(Sens_Acc1) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidAccSens(Sens_Acc2) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidAccSens(Sens_Acc3) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }
    if (SCH1_isValidDecimation(Dec_Acc2) == false) {
        return SCH1_ERR_INVALID_PARAM;
    }

    // Set sensitivities for Acc_XYZ1 (interpolated) and Acc_XYZ2 (decimated)
    // outputs. Also set decimation for Acc_XYZ2.
    requestFrame_Acc12_Ctrl = REQ_SET_ACC12_CTRL;
    dataField = SCH1_convertAccSensToBitfield(Sens_Acc1);
    dataField <<= 3;
    bitField = SCH1_convertAccSensToBitfield(Sens_Acc2);
    dataField |= bitField;
    dataField <<= 3;
    bitField = SCH1_convertDecimationToBitfield(Dec_Acc2);
    dataField |= bitField;
    dataField <<= 3;
    dataField |= bitField;
    dataField <<= 3;
    dataField |= bitField;

    requestFrame_Acc12_Ctrl |= dataField;
    requestFrame_Acc12_Ctrl <<= 8;
    CRCvalue = CRC8(requestFrame_Acc12_Ctrl);
    requestFrame_Acc12_Ctrl |= CRCvalue;
    spi48_send_request(requestFrame_Acc12_Ctrl);

    // Set sensitivity for Acc_XYZ3 (interpolated) output.
    requestFrame_Acc3_Ctrl = REQ_SET_ACC3_CTRL;
    dataField = SCH1_convertAccSensToBitfield(Sens_Acc3);
    requestFrame_Acc3_Ctrl |= dataField;
    requestFrame_Acc3_Ctrl <<= 8;
    CRCvalue = CRC8(requestFrame_Acc3_Ctrl);
    requestFrame_Acc3_Ctrl |= CRCvalue;
    spi48_send_request(requestFrame_Acc3_Ctrl);

    // Read back sensitivity control register contents.
    spi48_send_request(REQ_READ_ACC12_CTRL);
    responseFrame_Acc12_Ctrl = spi48_send_request(REQ_READ_ACC3_CTRL);
    responseFrame_Acc3_Ctrl = spi48_send_request(REQ_READ_ACC3_CTRL);

    // Check that return frame is not blank.
    if ((responseFrame_Acc12_Ctrl == 0xFFFFFFFFFFFF) ||
        (responseFrame_Acc12_Ctrl == 0x00))
        return SCH1_ERR_OTHER;
    if ((responseFrame_Acc3_Ctrl == 0xFFFFFFFFFFFF) ||
        (responseFrame_Acc3_Ctrl == 0x00))
        return SCH1_ERR_OTHER;

    // Check that Source Address matches Target Address.
    if (((requestFrame_Acc12_Ctrl & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Acc12_Ctrl & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;
    if (((requestFrame_Acc3_Ctrl & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Acc3_Ctrl & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;

    // Check that read and written data match.
    if ((requestFrame_Acc12_Ctrl & DATA_FIELD_MASK) !=
        (responseFrame_Acc12_Ctrl & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;
    if ((requestFrame_Acc3_Ctrl & DATA_FIELD_MASK) !=
        (responseFrame_Acc3_Ctrl & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;

    return SCH1_OK;
}

/**
 * @brief Configures Data Ready (DRY) -pin
 *
 * @param polarity - Data Ready polarity control: 0 - high active (default), 1 -
 * low active. -1 = don't care
 * @param enable   - Data Ready -pin disable/enable
 *
 * @return SCH1_OK = success
 *         SCH1_ERR_* = failure. Please see header file for error definitions.
 */
int SCH1_setDRY(int8_t polarity, bool enable) {
    uint64_t requestFrame_User_If_Ctrl;
    uint64_t responseFrame_User_If_Ctrl;
    uint64_t dataContent;
    uint8_t CRCvalue;

    if ((polarity < -1) || (polarity > 1))
        return SCH1_ERR_INVALID_PARAM;

    // Read USER_IF_CTRL -register content
    spi48_send_request(REQ_READ_USER_IF_CTRL);
    responseFrame_User_If_Ctrl = spi48_send_request(REQ_READ_USER_IF_CTRL);
    dataContent = (responseFrame_User_If_Ctrl & DATA_FIELD_MASK) >> 8;

    if (polarity == 0)
        dataContent &= (uint16_t)~0x40; // Set DRY active high (0b01000000)
    else if (polarity == 1)
        dataContent |= 0x40; // Set DRY active low

    if (enable)
        dataContent |= 0x20; // Set DRY enabled (0b00100000)
    else
        dataContent &= (uint16_t)~0x20; // Set DRY disabled

    requestFrame_User_If_Ctrl = REQ_SET_USER_IF_CTRL;
    requestFrame_User_If_Ctrl |= dataContent;
    requestFrame_User_If_Ctrl <<= 8;
    CRCvalue = CRC8(requestFrame_User_If_Ctrl);
    requestFrame_User_If_Ctrl |= CRCvalue;
    spi48_send_request(requestFrame_User_If_Ctrl);

    // Read back sensitivity control register contents.
    spi48_send_request(REQ_READ_USER_IF_CTRL);
    responseFrame_User_If_Ctrl = spi48_send_request(REQ_READ_USER_IF_CTRL);

    // Check that return frame is not blank.
    if ((responseFrame_User_If_Ctrl == 0xFFFFFFFFFFFF) ||
        (responseFrame_User_If_Ctrl == 0x00))
        return SCH1_ERR_OTHER;

    // Check that Source Address matches Target Address.
    if (((requestFrame_User_If_Ctrl & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_User_If_Ctrl & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;

    // Check that read and written data match.
    if ((requestFrame_User_If_Ctrl & DATA_FIELD_MASK) !=
        (responseFrame_User_If_Ctrl & DATA_FIELD_MASK))
        return SCH1_ERR_OTHER;

    return SCH1_OK;
}

/**
 * @brief Activates/deactivates SCH1 measurement mode and sets the EOI (End Of
 * Initialization) bit if needed.
 *
 * @param enableSensor - Enables/disables the sensor.
 * @param setEOI - Sets EOI-bit. Locks all R/W registers, except soft reset. Can
 * only be set when no errors in common status.
 *
 * @return SCH1_OK = success
 *         SCH1_ERR_* = failure. Please see header file for error definitions.
 */
int SCH1_enableMeas(bool enableSensor, bool setEOI) {
    uint64_t requestFrame_Mode_Ctrl;
    uint64_t responseFrame_Mode_Ctrl;
    uint8_t CRCvalue;

    requestFrame_Mode_Ctrl = REQ_SET_MODE_CTRL;

    // Handle EN_SENSOR -bit
    if (enableSensor)
        requestFrame_Mode_Ctrl |= 0x01;

    // Handle EOI_CTRL -bit
    if (setEOI)
        requestFrame_Mode_Ctrl |= 0x02;

    requestFrame_Mode_Ctrl <<= 8;
    CRCvalue = CRC8(requestFrame_Mode_Ctrl);
    requestFrame_Mode_Ctrl |= CRCvalue;
    spi48_send_request(requestFrame_Mode_Ctrl);

    // Read back sensitivity control register contents.
    spi48_send_request(REQ_READ_MODE_CTRL);
    responseFrame_Mode_Ctrl = spi48_send_request(REQ_READ_MODE_CTRL);

    // Check that return frame is not blank.
    if ((responseFrame_Mode_Ctrl == 0xFFFFFFFFFFFF) ||
        (responseFrame_Mode_Ctrl == 0x00))
        return SCH1_ERR_OTHER;

    // Check that Source Address matches Target Address.
    if (((requestFrame_Mode_Ctrl & TA_FIELD_MASK) >> 38) !=
        ((responseFrame_Mode_Ctrl & SA_FIELD_MASK) >> 37))
        return SCH1_ERR_OTHER;

    return SCH1_OK;
}

/**
 * @brief Read status register values.
 *
.* @param Status - reference to SCH1 status register structure.
 *
 * @return SCH1_MT_OK = success, SCH1_MT_ERR_* = failure. Please see header file
for error definitions.
 */
int SCH1_getStatus(SCH1_status_t *Status) {
    if (!Status) {
        return SCH1_ERR_NULL_POINTER;
    }

    spi48_send_request(REQ_READ_STAT_SUM);
    Status->Summary =
        SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_SUM_SAT));
    Status->Summary_Sat =
        SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_COM));
    Status->Common =
        SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_RATE_COM));
    Status->Rate_Common =
        SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_RATE_X));
    Status->Rate_X =
        SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_RATE_Y));
    Status->Rate_Y =
        SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_RATE_Z));
    Status->Rate_Z = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_ACC_X));
    Status->Acc_X = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_ACC_Y));
    Status->Acc_Y = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_ACC_Z));
    Status->Acc_Z = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_STAT_ACC_Z));

    return SCH1_OK;
}

/**
 * @brief Initialize the SCH1 sensor.
 *
 * @param sFilter - structure containing filter settings for all channels.
 *        sSensitivity - structure containing sensitivity settings for all
 * channels. sDecimation - structure containing decimation settings for
 * decimated channels. enableDRY - true = enable DRY interrupt, false =
 disable
 * DRY interrupt.
 *
 * @return SCH1_OK = success
 *         SCH1_ERR_* = failure. Please see header file for error
 definitions.
 */
int SCH1_init(SCH1_filter_t sFilter, SCH1_sensitivity_t sSensitivity,
              SCH1_decimation_t sDecimation, bool enableDRY) {
    int ret = SCH1_OK;
    uint8_t startup_attempt = 0;
    bool SCH1status = false;
    SCH1_status_t SCH1statusAll;

    // SCH1 startup sequence specified in section "5 Component Operation,
    // Reset and Power Up" in the data sheet.

    SCH1_reset(); // Reset sensor

    for (startup_attempt = 0; startup_attempt < 2; startup_attempt++) {
        // Wait 32 ms for the non-volatile memory (NVM) Read
        hw_delay(32);

        // Set user controls
        SCH1_setFilters(sFilter.Rate12, sFilter.Acc12, sFilter.Acc3);
        SCH1_setRateSensDec(sSensitivity.Rate1, sSensitivity.Rate2,
                            sDecimation.Rate2);
        SCH1_setAccSensDec(sSensitivity.Acc1, sSensitivity.Acc2,
                           sSensitivity.Acc3, sDecimation.Acc2);
        if (enableDRY)
            SCH1_setDRY(0, true); // 0 = DRY active high
        else
            SCH1_setDRY(0, false);

        // Write EN_SENSOR = 1
        SCH1_enableMeas(true, false);

        // Wait 215 ms
        hw_delay(215);

        // Read all status registers once. No critization
        SCH1_getStatus(&SCH1statusAll);

        // Write EOI = 1 (End of Initialization command)
        SCH1_enableMeas(true, true);

        // Wait 3 ms
        hw_delay(3);

        // Read all status registers twice.
        SCH1_getStatus(&SCH1statusAll);
        SCH1_getStatus(&SCH1statusAll);

        // Check that all status registers have OK status.
        if (!SCH1_verifyStatus(&SCH1statusAll)) {
            SCH1status = false;
            SCH1_reset(); // Sensor failed, reset and retry.
        } else {
            SCH1status = true;
            break;
        }

    } // for (startup_attempt = 0; startup_attempt < 2; startup_attempt++)

    if (SCH1status != true)
        ret = SCH1_ERR_SENSOR_INIT;

    return ret;
}

/**
 * @brief Read rate, acceleration and temperature data from sensor. Called by
 * sampling_callback()
 *
 * @param data - pointer to "raw" data from sensor
 *
 * @return None
 */
void SCH1_getData(SCH1_raw_data_t *data) {
    spi48_send_request(REQ_READ_RATE_X1);
    uint64_t rate_x_raw = spi48_send_request(REQ_READ_RATE_Y1);
    uint64_t rate_y_raw = spi48_send_request(REQ_READ_RATE_Z1);
    uint64_t rate_z_raw = spi48_send_request(REQ_READ_ACC_X1);
    uint64_t acc_x_raw = spi48_send_request(REQ_READ_ACC_Y1);
    uint64_t acc_y_raw = spi48_send_request(REQ_READ_ACC_Z1);
    uint64_t acc_z_raw = spi48_send_request(REQ_READ_TEMP);
    uint64_t temp_raw = spi48_send_request(REQ_READ_TEMP);

    // Get possible frame errors
    uint64_t miso_words[] = {rate_x_raw, rate_y_raw, rate_z_raw, acc_x_raw,
                             acc_y_raw,  acc_z_raw,  temp_raw};
    data->frame_error = SCH1_check_48bit_frame_error(
        miso_words, (sizeof(miso_words) / sizeof(uint64_t)));

    // Parse MISO data to structure
    data->Rate1_raw[0] = SPI48_DATA_INT32(rate_x_raw);
    data->Rate1_raw[1] = SPI48_DATA_INT32(rate_y_raw);
    data->Rate1_raw[2] = SPI48_DATA_INT32(rate_z_raw);
    data->Acc1_raw[0] = SPI48_DATA_INT32(acc_x_raw);
    data->Acc1_raw[1] = SPI48_DATA_INT32(acc_y_raw);
    data->Acc1_raw[2] = SPI48_DATA_INT32(acc_z_raw);

    // Temperature data is always 16 bits wide. Drop 4 LSBs as they are not
    // used.
    data->Temp_raw = SPI48_DATA_INT32(temp_raw) >> 4;
}

char toHexChar(uint8_t n) {
    n &= 0xF;
    if (n < 10) {
        return n + '0';
    }
    return n + ('A' - 10);
}

void get_snbr(char *strBuffer) {
    uint16_t sn_id1, sn_id2, sn_id3;
    spi48_send_request(REQ_READ_SN_ID1);
    sn_id1 = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_SN_ID2));
    sn_id2 = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_SN_ID3));
    sn_id3 = SPI48_DATA_UINT16(spi48_send_request(REQ_READ_SN_ID3));

    // Build serial number string
    // We don't have snprintf, but this is left here for reference
    // snprintf(strBuffer, 14, "%05d%01X%04X", sn_id2, sn_id1 & 0x000F, sn_id3);
    strBuffer[0] = (sn_id2 / 10000) + '0';
    strBuffer[1] = ((sn_id2 / 1000) % 10) + '0';
    strBuffer[2] = ((sn_id2 / 100) % 10) + '0';
    strBuffer[3] = ((sn_id2 / 10) % 10) + '0';
    strBuffer[4] = (sn_id2 % 10) + '0';
    strBuffer[5] = toHexChar(sn_id1);
    strBuffer[6] = toHexChar(sn_id3 >> 12);
    strBuffer[7] = toHexChar(sn_id3 >> 8);
    strBuffer[8] = toHexChar(sn_id3 >> 4);
    strBuffer[9] = toHexChar(sn_id3 >> 0);
    strBuffer[10] = '\0';
}
