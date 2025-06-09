#include "board.h"
#include "IOPin.h"
#include "sensor_comms.h"
#include "config.h"
#include <Adafruit_MAX1704X.h>

#if MQTT == 1
  #include "mqtt.h"
#elif FTP == 1
  #include "ftp.h"
#endif

#if LORA_MODE == 1
  #include "rak.h"
#elif WIFI_MODE == 1
  #include "network.h"
#endif // WIFI_MODE

Adafruit_MAX17048 maxlipo;

esp_sleep_wakeup_cause_t wakeup_reason;
DataInfor data_info;
bool smart_config = false;
bool motion = false;
#if FTP == 1
  RTC_DATA_ATTR int file_num = 0;
  char file[32];
#endif

void printMemoryStats();
void getFinalData();

void setup()
{
    Serial.begin(115200);
    my_delay_ms(500);
    wakeup_reason = get_wakeup_reason();

#if LORA_MODE == 1
    SvRAK.begin();
    SvRAK.waitForReboot();
#endif

    while (SvButton.state == LOW)
    {
        if (millis() - SvButton._last_change >= HOLD_TIME)
        {
            smart_config = true;
            break;
        }
        SvButton.state = digitalRead(BUTTON_ALERT_PIN);
        my_delay_ms(10);
    }

#if WIFI_MODE == 1
    if (!SvConfig.getParameters() && !smart_config)
    {
        // Notify the user of a missing configuration information error 
        // and then go into deep sleep mode.
        led_indicator(false);
        enter_deep_sleep();
    }
#endif

    if (smart_config)
    {
#if WIFI_MODE == 1
        SvNetwork.configuration();
#elif LORA_MODE == 1
        SvConfig.configuration();
#endif
    }

    // Init I2C
    Wire.setPins(I2C_SDA_PIN, I2C_SCL_PIN);
    // Initialize MAX17048
    if (!maxlipo.begin())
    {
        DEBUG_SERIAL("Failed to initialize MAX17048 Sensor.");
    }
    else
    {
        DEBUG_SERIAL("Initialized MAX17048.");
    }
    sensor_init(wakeup_reason);

    if (wakeup_reason == ESP_SLEEP_WAKEUP_UNDEFINED)
    {
        DEBUG_SERIAL("Calibrating IMU... Please don't move");
        double *imu_calib = imu_calibrate();
        SvConfig.accelX = static_cast<int16_t>(round(imu_calib[0] * 1000)); // mg
        SvConfig.accelY = static_cast<int16_t>(round(imu_calib[1] * 1000)); // mg
        SvConfig.accelZ = static_cast<int16_t>(round(imu_calib[2] * 1000)); // mg
        SvConfig.storeAcceleration();
        delete[] imu_calib;
    }

    // Load configuration from NVS
    SvConfig.getAcceleration();

#if WIFI_MODE == 1
    // WiFi connection
    SvNetwork.checkWifiConnection();
    my_delay_ms(50);

  #if MQTT == 1
    SvMQTT.setup();
  #endif // MQTT
#elif LORA_MODE == 1
    SvConfig.getLoraConfiguration();
    SvRAK.waitATOK(5000);
    if (wakeup_reason == ESP_SLEEP_WAKEUP_UNDEFINED)
    {
        SvRAK.config();
    }
    SvRAK.waitJoinNetwork(wakeup_reason);
#endif // WIFI_MODE

    DEBUG_SERIAL("Version: Smart Vibration %s", VERION_STR);
}

void loop()
{
    memset(&data_info, 0, sizeof(DataInfor));

    float value = maxlipo.cellVoltage();
    data_info.vbat = isnan(value) ? 0 : static_cast<uint16_t>(value * 1000);
    DEBUG_SERIAL("Baterry: %u mV", data_info.vbat);

    value = maxlipo.cellPercent();
    data_info.bat_percent = isnan(value) ? 0 : value;
    DEBUG_SERIAL("Percent: %.2f %%", data_info.bat_percent);

    temp_hum_monitoring(&data_info);

#if FTP == 0
    vibration_monitoring(&data_info);
    perform_fft(&data_info);
    getFinalData();
#endif

#if LORA_MODE == 1
    SvRAK.uplinkMessage(data_info);
    SvRAK.disable();
    SvRAK.end();

#elif WIFI_MODE == 1
    #if MQTT == 1
    SvMQTT.publishRawData(&data_info);
    SvMQTT.client.loop();

    #elif FTP == 1
    snprintf(file, sizeof(file), "vibration_data_%d.csv", file_num++);
    unsigned char *csvBuffer = (unsigned char *)calloc((NUM_SAMPLE + 4) * 32, sizeof(unsigned char));
    if (!csvBuffer)
    {
        DEBUG_SERIAL("csvBuffer: Memory allocation failed");
        free(csvBuffer);
    }
    else
    {
        create_csv_file(csvBuffer);
        perform_fft(&data_info);
        getFinalData();

        SvFTP.open();
        SvFTP.sendFile(csvBuffer, file);
        SvFTP.close();

        memset(file, 0, sizeof(file));
        free(csvBuffer); csvBuffer = NULL;
    }
    #endif // MQTT or FTP
#endif // WIFI_MODE

    my_delay_ms(1500);
    enter_deep_sleep(SvConfig.intervalSend);
}

void printMemoryStats() {
    DEBUG_SERIAL("========== [ MEMORY STATS ] ==========");
    DEBUG_SERIAL("Total heap         = %u", ESP.getHeapSize());
    DEBUG_SERIAL("Free heap          = %u", ESP.getFreeHeap());
    DEBUG_SERIAL("Min free heap      = %u", ESP.getMinFreeHeap());
    DEBUG_SERIAL("Max alloc heap     = %u", ESP.getMaxAllocHeap());
    DEBUG_SERIAL("======================================");
}

void getFinalData()
{
    if (motion)
    {
        vibration_calculator(data_info.Ax_raw, data_info.Ax_rms, data_info.Ax_peak, data_info.Vx_rms, data_info.Vx_peak);
        vibration_calculator(data_info.Ay_raw, data_info.Ay_rms, data_info.Ay_peak, data_info.Vy_rms, data_info.Vy_peak);
        vibration_calculator(data_info.Az_raw, data_info.Az_rms, data_info.Az_peak, data_info.Vz_rms, data_info.Vz_peak);
    }
    else
    {
        data_info.Ax_rms = 0;
        data_info.Ax_peak = 0;
        data_info.Vx_rms = 0;
        data_info.Vx_peak = 0;

        data_info.Ay_rms = 0;
        data_info.Ay_peak = 0;
        data_info.Vy_rms = 0;
        data_info.Vy_peak = 0;

        data_info.Az_rms = 0;
        data_info.Az_peak = 0;
        data_info.Vz_rms = 0;
        data_info.Vz_peak = 0;
    }

    DEBUG_SERIAL("---------------------Vibration all data----------------------");
    DEBUG_SERIAL("X - aRMS: %.4f g  aPeak: %.4f g  vRMS: %.4f mm/s  vPeak: %.4f mm/s", data_info.Ax_rms, data_info.Ax_peak, data_info.Vx_rms, data_info.Vx_peak);
    DEBUG_SERIAL("Y - aRMS: %.4f g  aPeak: %.4f g  vRMS: %.4f mm/s  vPeak: %.4f mm/s", data_info.Ay_rms, data_info.Ay_peak, data_info.Vy_rms, data_info.Vy_peak);
    DEBUG_SERIAL("Z - aRMS: %.4f g  aPeak: %.4f g  vRMS: %.4f mm/s  vPeak: %.4f mm/s", data_info.Az_rms, data_info.Az_peak, data_info.Vz_rms, data_info.Vz_peak);
    DEBUG_SERIAL("---------------------------------------------------------");
}