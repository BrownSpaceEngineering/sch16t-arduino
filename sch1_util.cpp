#include "sch1_util.h"

/**
 * @brief Calculate CRC8 for the 48-bit SPI-frame.
 *
 * @param SPIframe - 48-bit SPI-frame for which the CRC is calculated.
 *
 * @return CRC for the given SPI-frame.
 */
uint8_t CRC8(uint64_t SPIframe) {
    uint64_t data = SPIframe & 0xFFFFFFFFFF00LL;
    uint8_t crc = 0xFF;

    for (int i = 47; i >= 0; i--) {
        uint8_t data_bit = (data >> i) & 0x01;
        crc = crc & 0x80 ? (uint8_t)((crc << 1) ^ 0x2F) ^ data_bit
                         : (uint8_t)(crc << 1) | data_bit;
    }

    return crc;
}

/**
 * @brief Check if 48-bit MISO frames have any error bits set. Return true on
 * the first error encountered.
 *
 * @param data - pointer to 48-bit MISO frames from sensor
 *        size - number of frames to check
 *
 * @return true = any error bit set
 *         false = no error
 */
bool SCH1_check_48bit_frame_error(uint64_t *data, int size) {
    for (int i = 0; i < size; i++) {
        uint64_t value = data[i];
        if (value & ERROR_FIELD_MASK)
            return true;
    }

    return false;
}

/**
 * @brief Checks if the filter value given as parameter is valid.
 *
 * @param Freq - Filter corner frequency [Hz]
 * @note  Value SCH1_FILTER_BYPASS means filter bypass mode.
 *
 * @return true = valid
 *         false = invalid
 */
bool SCH1_isValidFilterFreq(uint32_t Freq) {
    if (Freq == 13 || Freq == 30 || Freq == 68 || Freq == 235 || Freq == 280 ||
        Freq == 370 || Freq == SCH1_FILTER_BYPASS)
        return true;
    else
        return false;
}

/**
 * @brief Checks if the sensitivity value given as parameter is a valid
 * accelerometer sensitivity.
 *
 * @param Sens - Sensitivity value [LSB/m/s2]
 *
 * @return true = valid
 *         false = invalid
 */
bool SCH1_isValidAccSens(uint32_t Sens) {
    if (Sens == 3200 || Sens == 6400 || Sens == 12800 || Sens == 25600)
        return true;
    else
        return false;
}

/**
 * @brief Checks if the decimation value given as parameter is valid.
 *
 * @param Decimation - Decimation ratio
 *
 * @return true = valid
 *         false = invalid
 */
bool SCH1_isValidDecimation(uint32_t Decimation) {
    if (Decimation == 2 || Decimation == 4 || Decimation == 8 ||
        Decimation == 16 || Decimation == 32)
        return true;
    else
        return false;
}

/**
 * @brief Checks if the sample rate given as parameter is valid.
 *
 * @param Freq - Sample rate [Hz]
 *
 * @return true = valid
 *         false = invalid
 */
bool SCH1_isValidSampleRate(uint32_t Freq) {
    if ((Freq >= 1) && (Freq <= 10000))
        return true;

    return false;
}

/**
 * @brief Checks if the sensitivity value given as parameter is a valid rate
 * sensitivity.
 *
 * @param Sens - Sensitivity value [LSB/dps]
 *
 * @return true = valid
 *         false = invalid
 */
bool SCH1_isValidRateSens(uint32_t Sens) {
    if (Sens == 1600 || Sens == 3200 || Sens == 6400)
        return true;
    else
        return false;
}

/**
 * @brief Verify if all status registers show OK condition.
 *
.* @param Status - reference to SCH1 status register structure.
 *
 * @return true = no status failures
 *         false = at least one status failure.
 */
bool SCH1_verifyStatus(SCH1_status_t *Status) {
    if (!Status) {
        return SCH1_ERR_NULL_POINTER;
    }

    if (Status->Summary != 0xffff)
        return false;
    if (Status->Summary_Sat != 0xffff)
        return false;
    if (Status->Common != 0xffff)
        return false;
    if (Status->Rate_Common != 0xffff)
        return false;
    if (Status->Rate_X != 0xffff)
        return false;
    if (Status->Rate_Y != 0xffff)
        return false;
    if (Status->Rate_Z != 0xffff)
        return false;
    if (Status->Acc_X != 0xffff)
        return false;
    if (Status->Acc_Y != 0xffff)
        return false;
    if (Status->Acc_Z != 0xffff)
        return false;

    return true;
}

/**
 * @brief Returns bitfield for setting output channel filters to desired
 * frequency value.
 *
 * @note Valid filter frequency values for all channels are: 13, 30, 68, 235,
 * 280, 370 [Hz]
 * @note SCH1_FILTER_BYPASS is used for filter bypass mode.
 * @note Here all XYZ-axis filters are set to same value.
 *
 * @param Freq - Filter for an output channel (Rate_XYZ1, Freq_Acc12,
 * Freq_Acc3).
 *
 * @return Equivalent bit field for building the filter setting SPI-frame.
 */
uint32_t SCH1_convertFilterToBitfield(uint32_t Freq) {
    switch (Freq) {
    case 13:
        return 0x092; // 010 010 010
    case 30:
        return 0x049; // 001 001 001
    case 68:
        return 0x000; // 000 000 000
    case 235:
        return 0x16D; // 101 101 101
    case 280:
        return 0x0DB; // 011 011 011
    case 370:
        return 0x124; // 100 100 100
    case SCH1_FILTER_BYPASS:
        return 0x1FF; // 111 111 111, filter bypass mode
    default:
        return 0x000;
    }
}

/**
 * @brief Returns bitfield for setting output channel rate sensitivities to
 * desired value.
 *
 * @note Valid sensitivity values for all rate channels are: 1600, 3200, 6400
 * [LSB/dps]
 *
 * @param Sens - Sensitivity for a rate output channel (Rate_XYZ1 & Rate_XYZ2).
 *
 * @return Equivalent bit field for building the rate sensitivity setting
 * SPI-frame.
 */
uint32_t SCH1_convertRateSensToBitfield(uint32_t Sens) {
    switch (Sens) {
    case 1600:
        return 0x02; // 010
    case 3200:
        return 0x03; // 011
    case 6400:
        return 0x04; // 100
    default:
        return 0x01;
    }
}

/**
 * @brief Returns bitfield for setting output channel rate decimation to desired
 * value.
 *
 * @note Valid decimation values for all rate channels are: 2, 4, 8, 16, 32
 *
 * @param Decimation - Decimation for output channel.
 *
 * @return Equivalent bit field for building the decimation setting SPI-frame.
 */
uint32_t SCH1_convertDecimationToBitfield(uint32_t Decimation) {
    switch (Decimation) {
    case 2:
        return 0x00; // 001
    case 4:
        return 0x01; // 010
    case 8:
        return 0x02; // 011
    case 16:
        return 0x03; // 100
    case 32:
        return 0x04; // 100
    default:
        return 0x00;
    }
}

/**
 * @brief Returns bitfield for setting output channel acc sensitivities to
 * desired value.
 *
 * @note Valid sensitivity values for all acc channels are: 3200, 6400, 12800,
 * 25600 [LSB/m/s2]
 *
 * @param Sens - Sensitivity for a rate output channel (Rate_XYZ1 & Rate_XYZ2).
 *
 * @return Equivalent bit field for building the rate sensitivity setting
 * SPI-frame.
 */
uint32_t SCH1_convertAccSensToBitfield(uint32_t Sens) {
    switch (Sens) {
    case 3200:
        return 0x01; // 001
    case 6400:
        return 0x02; // 010
    case 12800:
        return 0x03; // 011
    case 25600:
        return 0x04; // 100
    default:
        return 0x00;
    }
}

/**
 * @brief Convert summed raw data from sensor to real values. Also calculate
 * averages values.
 *
 * @param data_in - pointer to summed raw data from sensor
 *        data_out - pointer to converted values
 *
 * @return None
 */
void SCH1_convert_data(SCH1_raw_data_t *data_in, SCH1_result_t *data_out,
                       SCH1_sensitivity_t *sensitivity) {
    // Convert from raw counts to sensitivity
    for (int i = 0; i < 3; i++) {
        data_out->Rate1[i] =
            (float)data_in->Rate1_raw[i] / ((float)sensitivity->Rate1);
        data_out->Acc1[i] =
            (float)data_in->Acc1_raw[i] / ((float)sensitivity->Acc1);
    }
    // Convert temperature and calculate average
    data_out->Temp = ((float)data_in->Temp_raw) / 100.0f;
}
