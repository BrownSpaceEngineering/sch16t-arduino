#include "gyro_hw.h"
#include "pins.h"
#include "sch1.h"
#include "sch1_util.h"
#include <SPI.h>

// Circuit Diagram
// Note that any pins that are Arduino output → Gyroscope input need a voltage
// divider because the Arduino uses a 5V logic level, while the Gyroscope uses
// a 3.3V logic level. These are marked in the diagrams, and the voltage divider
// should be set up as follows, where R2 ≈ 2×R1 (e.g., R1 = 510 Ω, R2 = 1 kΩ).
//      [Arduino Pin>───────┐
//                         ┌┴┐
//                         │ │ R1
//                         └┬┘
//                          ├───────<Gyroscope Pin]
//                         ┌┴┐
//                         │ │ R2
//                         └┬┘
//                          │
//                          ⏚
// Arduino pins (→ represents output, ← represents input):
//      D13  → Gyroscope SCK w/ Voltage Divider
//      D12  ← Gyroscope MISO
//      D11  → Gyroscope MOSI w/ Voltage Divider
//      D10  → Gyroscope CS w/ Voltage Divider
//      D8   → Gyroscope EXTRESN w/ Voltage Divider
//      GND  — GND
//      3.3V — 3.3V
//
// Gyroscope pins:
//                         ┌───────────────────────┐
//                   GND ──┤ GND               GND ├── GND
// D8 w/ Voltage Divider ──┤ EXTRESN          V3P3 ├── 3.3V
//                    NC ──┤                    CS ├── D10 w/ Voltage Divider
//                    NC ──┤        SCH16XX   MISO ├── D12
//                    NC ──┤          PCB     MOSI ├── D11 w/ Voltage Divider
//                   GND ──┤ GND               SCK ├── D13 w/ Voltage Divider
//                   GND ──┤ GND                   ├── NC
//                  3.3V ──┤ VDDIO                 │
//                         └───────────────────────┘
// The TA8, TA9, and DRY_SYNC pins at the bottom of the board are not connected.

const SCH1_filter_t FILTER = {.Rate12 = 30, .Acc12 = 30, .Acc3 = 30};
const SCH1_sensitivity_t SENSITIVITY = {
    .Rate1 = 1600, .Rate2 = 1600, .Acc1 = 3200, .Acc2 = 3200, .Acc3 = 3200};
const SCH1_decimation_t DECIMATION = {.Rate2 = 32, .Acc2 = 32};

SCH1_raw_data_t SCH1_raw_data;
SCH1_result_t SCH1_result;
uint32_t num_samples = 0;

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
        Serial.println("Application halted");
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
    SCH1_convert_data(&SCH1_raw_data, &SCH1_result, &SENSITIVITY);
    print_sch1_converted_data(&SCH1_result);
    delay(100);
}
