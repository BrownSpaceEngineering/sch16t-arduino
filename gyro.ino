#include <SPI.h>

/**
 * Macros
 */
#define SPI48_DATA_INT32(a) (((int32_t)(((a) << 4) & 0xfffff000UL)) >> 12)
#define SPI48_DATA_UINT32(a) ((uint32_t)(((a) >> 8) & 0x000fffffUL))
#define SPI48_DATA_UINT16(a) ((uint16_t)(((a) >> 8) & 0x0000ffffUL))
#define GET_TEMPERATURE(a) ((a) / 100.0f)

/**
 * API return codes
 */
#define SCH1_OK 0
#define SCH1_ERR_NULL_POINTER -1
#define SCH1_ERR_INVALID_PARAM -2
#define SCH1_ERR_SENSOR_INIT -3
#define SCH1_ERR_OTHER -4

/**
 * SCH1 Standard requests
 */
// Rate and acceleration
#define REQ_READ_RATE_X1 0x0048000000AC
#define REQ_READ_RATE_Y1 0x00880000009A
#define REQ_READ_RATE_Z1 0x00C80000006D
#define REQ_READ_ACC_X1 0x0108000000F6
#define REQ_READ_ACC_Y1 0x014800000001
#define REQ_READ_ACC_Z1 0x018800000037
#define REQ_READ_ACC_X3 0x01C8000000C0
#define REQ_READ_ACC_Y3 0x02080000002E
#define REQ_READ_ACC_Z3 0x0248000000D9
#define REQ_READ_RATE_X2 0x0288000000EF
#define REQ_READ_RATE_Y2 0x02C800000018
#define REQ_READ_RATE_Z2 0x030800000083
#define REQ_READ_ACC_X2 0x034800000074
#define REQ_READ_ACC_Y2 0x038800000042
#define REQ_READ_ACC_Z2 0x03C8000000B5

// Status
#define REQ_READ_STAT_SUM 0x05080000001C
#define REQ_READ_STAT_SUM_SAT 0x0548000000EB
#define REQ_READ_STAT_COM 0x0588000000DD
#define REQ_READ_STAT_RATE_COM 0x05C80000002A
#define REQ_READ_STAT_RATE_X 0x0608000000C4
#define REQ_READ_STAT_RATE_Y 0x064800000033
#define REQ_READ_STAT_RATE_Z 0x068800000005
#define REQ_READ_STAT_ACC_X 0x06C8000000F2
#define REQ_READ_STAT_ACC_Y 0x070800000069
#define REQ_READ_STAT_ACC_Z 0x07480000009E

// Temperature and traceability
#define REQ_READ_TEMP 0x0408000000B1
#define REQ_READ_SN_ID1 0x0F4800000065
#define REQ_READ_SN_ID2 0x0F8800000053
#define REQ_READ_SN_ID3 0x0FC8000000A4
#define REQ_READ_COMP_ID 0x0F0800000092

// Filters
#define REQ_READ_FILT_RATE 0x0948000000FA
#define REQ_READ_FILT_ACC12 0x0988000000CC
#define REQ_READ_FILT_ACC3 0x09C80000003B
#define REQ_READ_RATE_CTRL 0x0A08000000D5
#define REQ_READ_ACC12_CTRL 0x0A4800000022
#define REQ_READ_ACC3_CTRL 0x0A8800000014
#define REQ_READ_MODE_CTRL 0x0D4800000010
#define REQ_SET_FILT_RATE                                                      \
    0x0968000000 // For building Rate_XYZ1/2 filter setting frame.
#define REQ_SET_FILT_ACC12                                                     \
    0x09A8000000 // For building Acc_XYZ1/2 filter setting frame.
#define REQ_SET_FILT_ACC3                                                      \
    0x09E8000000 // For building Acc_XYZ3 filter setting frame.

// Sensitivity and decimation
#define REQ_SET_RATE_CTRL                                                      \
    0x0A28000000 // For building Rate_XYZ1/2 sensitivity and
                 //     Rate_XYZ2 decimation setting frame.
#define REQ_SET_ACC12_CTRL                                                     \
    0x0A68000000 // For building Acc_XYZ1/2 sensitivity and
                 //     Acc_XYZ2 decimation setting frame.
#define REQ_SET_ACC3_CTRL                                                      \
    0x0AA8000000 // For building Acc_XYZ3 sensitivity setting frame.
#define REQ_SET_MODE_CTRL                                                      \
    0x0D68000000 // For building MODE-register setting frame.

// DRY/SYNC configuration
#define REQ_READ_USER_IF_CTRL 0x0CC80000007C
#define REQ_SET_USER_IF_CTRL                                                   \
    0x0CE8000000 // For building USER_IF_CTRL -register setting frame.

// Other
#define REQ_SOFTRESET 0x0DA800000AC3 // SPI soft reset command.

/**
 * Frame field masks
 */
#define TA_FIELD_MASK 0xFFC000000000
#define SA_FIELD_MASK 0x7FE000000000
#define DATA_FIELD_MASK 0x00000FFFFF00
#define CRC_FIELD_MASK 0x0000000000FF
#define ERROR_FIELD_MASK 0x001E00000000

/**
 * Filter bypass mode marker
 */
#define SCH1_FILTER_BYPASS 0

// SCH1 filters
typedef struct {
    uint16_t Rate12;
    uint16_t Acc12;
    uint16_t Acc3;
} SCH1_filter_t;

// SCH1 sensitivities
typedef struct {
    uint16_t Rate1;
    uint16_t Rate2;
    uint16_t Acc1;
    uint16_t Acc2;
    uint16_t Acc3;
} SCH1_sensitivity_t;

// SCH1 decimation
typedef struct {
    uint16_t Rate2;
    uint16_t Acc2;
} SCH1_decimation_t;

// SCH1 status data
typedef struct {
    uint16_t Summary;
    uint16_t Summary_Sat;
    uint16_t Common;
    uint16_t Rate_Common;
    uint16_t Rate_X;
    uint16_t Rate_Y;
    uint16_t Rate_Z;
    uint16_t Acc_X;
    uint16_t Acc_Y;
    uint16_t Acc_Z;
} SCH1_status_t;

// SCH1 raw unprocessed data values
typedef struct {
    int32_t Rate1_raw[3];
    int32_t Rate2_raw[3];
    int32_t Acc1_raw[3];
    int32_t Acc2_raw[3];
    int32_t Acc3_raw[3];
    int32_t Temp_raw;
    bool frame_error;
} SCH1_raw_data_t;

// SCH1 scaled measurement results
typedef struct {
    float Rate1[3];
    float Rate2[3];
    float Acc1[3];
    float Acc2[3];
    float Acc3[3];
    float Temp;
} SCH1_result_t;

constexpr int EXTRESN_PIN = 8;
constexpr int CS_PIN = 10;
constexpr int MOSI_PIN = 11;
constexpr int MISO_PIN = 12;
constexpr int SCK_PIN = 13;

const SCH1_filter_t FILTER = {.Rate12 = 30, .Acc12 = 30, .Acc3 = 30};
const SCH1_sensitivity_t SENSITIVITY = {
    .Rate1 = 1600, .Rate2 = 1600, .Acc1 = 3200, .Acc2 = 3200, .Acc3 = 3200};
const SCH1_decimation_t DECIMATION = {.Rate2 = 32, .Acc2 = 32};

SCH1_raw_data_t SCH1_raw_data;
SCH1_result_t SCH1_result;
uint32_t num_samples = 0;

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
    if (Status == NULL) {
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
    if (Status == NULL) {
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
        Serial.print("Attempt ");
        Serial.println(startup_attempt);
        // Wait 32 ms for the non-volatile memory (NVM) Read
        delay(32);

        // Set user controls
        Serial.println("Setting filters...");
        SCH1_setFilters(sFilter.Rate12, sFilter.Acc12, sFilter.Acc3);
        Serial.println("Setting rate sensitivity...");
        SCH1_setRateSensDec(sSensitivity.Rate1, sSensitivity.Rate2,
                            sDecimation.Rate2);
        Serial.println("Setting acc sensitivity...");
        SCH1_setAccSensDec(sSensitivity.Acc1, sSensitivity.Acc2,
                           sSensitivity.Acc3, sDecimation.Acc2);
        if (enableDRY)
            SCH1_setDRY(0, true); // 0 = DRY active high
        else
            SCH1_setDRY(0, false);

        // Write EN_SENSOR = 1
        SCH1_enableMeas(true, false);

        // Wait 215 ms
        delay(215);

        // Read all status registers once. No critization
        SCH1_getStatus(&SCH1statusAll);

        // Write EOI = 1 (End of Initialization command)
        SCH1_enableMeas(true, true);

        // Wait 3 ms
        delay(3);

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

/**
 * @brief Convert summed raw data from sensor to real values. Also calculate
 * averages values.
 *
 * @param data_in - pointer to summed raw data from sensor
 *        data_out - pointer to converted values
 *
 * @return None
 */
void SCH1_convert_data(SCH1_raw_data_t *data_in, SCH1_result_t *data_out) {
    // Convert from raw counts to sensitivity
    for (int i = 0; i < 3; i++) {
        data_out->Rate1[i] =
            (float)data_in->Rate1_raw[i] / ((float)SENSITIVITY.Rate1);
        data_out->Acc1[i] =
            (float)data_in->Acc1_raw[i] / ((float)SENSITIVITY.Acc1);
    }
    // Convert temperature and calculate average
    data_out->Temp = ((float)data_in->Temp_raw) / 100.0f;
}

char toHexChar(uint8_t n) {
    n &= 0xF;
    if (n < 10) {
        return n + '0';
    }
    return 'A' - 10 + n;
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

void setup() {
    Serial.begin(115200);
    digitalWrite(EXTRESN_PIN, HIGH);
    digitalWrite(CS_PIN, HIGH);
    pinMode(EXTRESN_PIN, OUTPUT);
    pinMode(CS_PIN, OUTPUT);
    pinMode(MOSI_PIN, OUTPUT);
    pinMode(MISO_PIN, INPUT);
    pinMode(SCK_PIN, OUTPUT);

    SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));

    Serial.println("Initializing sensor...");
    // Initialize the sensor
    int init_status = SCH1_init(FILTER, SENSITIVITY, DECIMATION, false);
    if (init_status != SCH1_OK) {
        Serial.print("ERROR: SCH1_init failed with code: ");
        Serial.println(init_status);
        Serial.println("Applicaiton halted");
        delay(10);
        while (true)
            ;
    }
    Serial.println("Sensor successfully initialized!");

    char serial_num[15];
    get_snbr(serial_num);
    Serial.println(serial_num);
}

void print_sch1_raw_data(SCH1_raw_data_t *data) {
    Serial.print("Rate1_raw[0]: ");
    Serial.println(data->Rate1_raw[0]);
    Serial.print("Rate1_raw[1]: ");
    Serial.println(data->Rate1_raw[1]);
    Serial.print("Rate1_raw[2]: ");
    Serial.println(data->Rate1_raw[2]);
    // Serial.print("Rate2_raw[0]: ");
    // Serial.println(data->Rate2_raw[0]);
    // Serial.print("Rate2_raw[1]: ");
    // Serial.println(data->Rate2_raw[1]);
    // Serial.print("Rate2_raw[2]: ");
    // Serial.println(data->Rate2_raw[2]);
    Serial.print("Acc1_raw[0]: ");
    Serial.println(data->Acc1_raw[0]);
    Serial.print("Acc1_raw[1]: ");
    Serial.println(data->Acc1_raw[1]);
    Serial.print("Acc1_raw[2]: ");
    Serial.println(data->Acc1_raw[2]);
    // Serial.print("Acc2_raw[0]: ");
    // Serial.println(data->Acc2_raw[0]);
    // Serial.print("Acc2_raw[1]: ");
    // Serial.println(data->Acc2_raw[1]);
    // Serial.print("Acc2_raw[2]: ");
    // Serial.println(data->Acc2_raw[2]);
    // Serial.print("Acc3_raw[0]: ");
    // Serial.println(data->Acc3_raw[0]);
    // Serial.print("Acc3_raw[1]: ");
    // Serial.println(data->Acc3_raw[1]);
    // Serial.print("Acc3_raw[2]: ");
    // Serial.println(data->Acc3_raw[2]);
    Serial.print("Temp_raw: ");
    Serial.println(data->Temp_raw);
}

void print_sch1_converted_data(SCH1_result_t *data) {
    Serial.print("Rate1[0]: ");
    Serial.println(data->Rate1[0]);
    Serial.print("Rate1[1]: ");
    Serial.println(data->Rate1[1]);
    Serial.print("Rate1[2]: ");
    Serial.println(data->Rate1[2]);
    // Serial.print("Rate2_raw[0]: ");
    // Serial.println(data->Rate2_raw[0]);
    // Serial.print("Rate2_raw[1]: ");
    // Serial.println(data->Rate2_raw[1]);
    // Serial.print("Rate2_raw[2]: ");
    // Serial.println(data->Rate2_raw[2]);
    Serial.print("Acc1[0]: ");
    Serial.println(data->Acc1[0]);
    Serial.print("Acc1[1]: ");
    Serial.println(data->Acc1[1]);
    Serial.print("Acc1[2]: ");
    Serial.println(data->Acc1[2]);
    // Serial.print("Acc2_raw[0]: ");
    // Serial.println(data->Acc2_raw[0]);
    // Serial.print("Acc2_raw[1]: ");
    // Serial.println(data->Acc2_raw[1]);
    // Serial.print("Acc2_raw[2]: ");
    // Serial.println(data->Acc2_raw[2]);
    // Serial.print("Acc3_raw[0]: ");
    // Serial.println(data->Acc3_raw[0]);
    // Serial.print("Acc3_raw[1]: ");
    // Serial.println(data->Acc3_raw[1]);
    // Serial.print("Acc3_raw[2]: ");
    // Serial.println(data->Acc3_raw[2]);
    Serial.print("Temp: ");
    Serial.println(data->Temp);
}

void loop() {
    SCH1_getData(&SCH1_raw_data);
    num_samples++;
    Serial.println();
    Serial.print("Sample number: ");
    Serial.println(num_samples);
    print_sch1_raw_data(&SCH1_raw_data);
    SCH1_convert_data(&SCH1_raw_data, &SCH1_result);
    print_sch1_converted_data(&SCH1_result);
    delay(100);
}
