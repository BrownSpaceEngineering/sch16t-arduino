#ifndef SCH1_H
#define SCH1_H

#include <stdint.h>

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

int SCH1_setFilters(uint32_t Freq_Rate12, uint32_t Freq_Acc12,
                    uint32_t Freq_Acc3);
int SCH1_setRateSensDec(uint16_t Sens_Rate1, uint16_t Sens_Rate2,
                        uint16_t Dec_Rate2);
int SCH1_setAccSensDec(uint16_t Sens_Acc1, uint16_t Sens_Acc2,
                       uint16_t Sens_Acc3, uint16_t Dec_Acc2);
int SCH1_setDRY(int8_t polarity, bool enable);
int SCH1_enableMeas(bool enableSensor, bool setEOI);
int SCH1_getStatus(SCH1_status_t *Status);
int SCH1_init(SCH1_filter_t sFilter, SCH1_sensitivity_t sSensitivity,
              SCH1_decimation_t sDecimation, bool enableDRY);
void SCH1_getData(SCH1_raw_data_t *data);
void get_snbr(char *strBuffer);

#endif
