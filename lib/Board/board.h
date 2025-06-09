#ifndef _BOARD_H_
#define _BOARD_H_

#include <Arduino.h>

#define HW_VERSION 1
#define VERION_STR "1.0"

/* DEBUG */
#if SERIAL_DEBUG
#define DEBUG_SERIAL(msg, ...) log_msgfmt(msg, ##__VA_ARGS__)
#else
#define DEBUG_SERIAL
#endif

/* BATTERY */
#define VBAT_ADC_AREF       3.3f
#define VBAT_BATVOLT_R1     1.0f
#define VBAT_BATVOLT_R2     2.0f
#define DEFAULT_VREF        1100

/* RAK */
#define RAK_EN_PIN          1
#define RAK_RX_PIN          20
#define RAK_TX_PIN          21

/* I2C */
#define I2C_SCL_PIN         6
#define I2C_SDA_PIN         7

/* SPI */
#define SPI_SCK_PIN         4
#define SPI_SDI_PIN         5
#define SPI_SDO_PIN         3
#define SPI_CS_PIN          10
#define SPI_FREQ            4000000

/* FFT */
#define FREQUENCY           5376
#define NUM_CALIB_SAMPLE    1000
#define NUM_SAMPLE          2048

/* MQTT */
#define MQTT_PORT           1883

/* LED */
#define NETWORK_LED_PIN     8

/* Button */
#define BUTTON_ALERT_PIN    2
#define HOLD_TIME           3000 //ms

/* Sensor */
#define INT1_PIN            0

/* Config */
#define CONFIG_TIME             120000  //ms
#define CONFIG_PORTAL_TIMEOUT   150     //s
#define WIFI_CONNECT_TIMEOUT    60000   //ms

/* WiFi */
#define AP_NAME "Smart-Vibration"
#define AP_PW   "12345678"

/* Default configuration */
#define INTERVAL_DEFAULT        15 // seconds
#define NW_JOIN_MODE_DEFAULT    "OTAA"
#define APP_KEY_DEFAULT         "94E44A5A0D273C46E27D5805C6B6CDEF"
#define DEV_EUI_DEFAULT         "47E9b1B92FC3947F"
#define CLASS_DEFAULT           "A"
#define BAND_DEFAULT            9 // AS923-2
#define DATARATE_DEFAULT        2
#define ADR_DEFAULT             1

esp_timer_handle_t run_in_periodic_timer(esp_timer_cb_t cb, uint64_t period_ms);

void flecker();

void led_indicator(bool success);

void log_msgfmt(const char *msg="", ...);

void sensor_init(esp_sleep_wakeup_cause_t wakeup_reason);

esp_sleep_wakeup_cause_t get_wakeup_reason();

void enter_deep_sleep(int sleep_time = -1);

// uint16_t get_battery();

inline void my_delay_ms(long mSeconds)
{
    vTaskDelay(mSeconds / portTICK_RATE_MS);
}
inline void my_delay_us(long uSeconds)
{
    esp_rom_delay_us(uSeconds);
}

extern int wakeupPin;
extern bool motion;

#endif /* _BOARD_H_ */
