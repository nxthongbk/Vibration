#include "board.h"
#include "IOPin.h"
#include "sensor_comms.h"
#include "network.h"
#include <esp_wifi.h>
#include <driver/adc.h>
#include <esp_adc_cal.h>

int wakeupPin = -1;

///////////////////////////////// COMMON FUNCTIONS /////////////////////////////////

esp_timer_handle_t run_in_periodic_timer(esp_timer_cb_t cb, uint64_t period_ms)
{
    esp_timer_create_args_t timer_args;

    timer_args.callback = cb;
    timer_args.arg = NULL;
    timer_args.dispatch_method = ESP_TIMER_TASK;
    esp_timer_handle_t timer;
    esp_timer_create(&timer_args, &timer);
    esp_timer_start_periodic(timer, period_ms); // period (in microseconds)

    return timer;
}

void flecker()
{
    SvNwLed.on();
    my_delay_ms(500);
    SvNwLed.off();
    my_delay_ms(500);
}

void led_indicator(bool success)
{
    if (success) // // Blink LED 3 times to indicate configuration is ready
    {
        for (int i = 0; i < 3; i++)
        {
            SvNwLed.on();
            my_delay_ms(100);
            SvNwLed.off();
            if (i != 2)
            {
                my_delay_ms(100);
            }
        }
    }
    else // Blink LED 2 times then keep it on (held during deep sleep) to indicate configuration is not ready
    {
        for (int i = 0; i < 2; i++)
        {
            SvNwLed.on();
            my_delay_ms(200);
            SvNwLed.off();
            my_delay_ms(200);
        }
        SvNwLed.on();
        gpio_hold_en(gpio_num_t(NETWORK_LED_PIN));
        gpio_deep_sleep_hold_en();
    }
}

void log_msgfmt(const char *msg, ...)
{
    if (!Serial || !Serial.availableForWrite())
    {
        return;
    }

    if (msg[0] == '\0')
    {
        Serial.println();
        return;
    }

    char buffer[200];
    int length = 0;

    va_list args;

    uint32_t curent_millis = millis();
    length = snprintf(buffer, sizeof(buffer), "[%lu] ", curent_millis);
    if (length < 0 || length >= sizeof(buffer))
    {
        return;
    }
    int remaining_buffer_size = sizeof(buffer) - length;
    char *msg_buffer = buffer + length;

    va_start(args, msg);
    length += vsnprintf(msg_buffer, remaining_buffer_size, msg, args);
    va_end(args);

    if (length + 1 < sizeof(buffer))
    {
        Serial.println(buffer);
    }
    else
    {
        buffer[sizeof(buffer) - 1] = '\0';
        Serial.println(buffer);
    }
}

////////////////////////////////// INIT FUNCTIONS //////////////////////////////////


void sensor_init(esp_sleep_wakeup_cause_t wakeup_reason)
{
    bool sensor_init;

    sensor_init = shtc3_comms(wakeup_reason);
    if (!sensor_init)
    {
        DEBUG_SERIAL("Failed to initialize SHCT3 Sensor.");
    }
    else
    {
        DEBUG_SERIAL("Initialized SHTC3.");
    }

    // Init LIS3DH with SPI
    sensor_init = lis3dh_comms(wakeup_reason);
    if (!sensor_init)
    {
        DEBUG_SERIAL("Failed to initialize LIS3DH Sensor.");
        DEBUG_SERIAL("ERROR: IMU Sensor");
        while (1)
        {
            my_delay_ms(10000);
            DEBUG_SERIAL("ERROR: IMU Sensor");
        }
    }
    else
    {
        DEBUG_SERIAL("Initialized LIS3DH.");
    }
}

////////////////////////////// SLEEP-WAKEUP FUNCTIONS //////////////////////////////

void enter_deep_sleep(int sleep_time /*second*/)
{
    // Setup wakeup pin
    SvButton.enableWakeup(LOW);
    // Cleanup before sleep
    esp_wifi_stop();
    SvNetwork.~Network();

    if (sleep_time > 0)
    {
        unsigned long _now = millis();
        if (sleep_time > static_cast<int>(_now / 1000))
        {
            sleep_time = sleep_time * 1000 - _now;
            DEBUG_SERIAL("Enabling timer wakeup, %d ms", sleep_time);
            ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(sleep_time) * 1000));
        }
        else
        {
            DEBUG_SERIAL("Enabling timer wakeup, %d ms", sleep_time * 1000);
            ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(sleep_time) * 1000000));
        }
    }

    DEBUG_SERIAL("Entering deep sleep...\r\n");
#if SERIAL_DEBUG
    my_delay_ms(50); // Wait for the log to be displayed completely on the Serial port
#endif
    esp_deep_sleep_start();
}

esp_sleep_wakeup_cause_t get_wakeup_reason()
{
    switch (esp_sleep_get_wakeup_cause())
    {
        case ESP_SLEEP_WAKEUP_TIMER:
        {
            wakeupPin = -1;
            return ESP_SLEEP_WAKEUP_TIMER;
        }

        case ESP_SLEEP_WAKEUP_GPIO:
        {
            uint64_t wakeup_pin_mask = esp_sleep_get_gpio_wakeup_status();
            if (wakeup_pin_mask != 0)
            {
                wakeupPin = __builtin_ffsll(wakeup_pin_mask) - 1;
            }
            else
            {
                wakeupPin = -1;
            }
            return ESP_SLEEP_WAKEUP_GPIO;
        }
        default:
            wakeupPin = -1;
            return ESP_SLEEP_WAKEUP_UNDEFINED;
    }
}

///////////////////////////////// SPECIAL FUNCTIONS ////////////////////////////////
// uint16_t get_battery()
// {
//     esp_adc_cal_characteristics_t adc_chars;

//     adc1_config_width(ADC_WIDTH_BIT_12);
//     adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_12);
//     esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_WIDTH_BIT_12, DEFAULT_VREF, &adc_chars);

//     uint32_t adc_reading = 0;
//     const int num_samples = 100;

//     for (int i = 0; i < num_samples; i++)
//     {
//         adc_reading += adc1_get_raw(ADC1_CHANNEL_0);
//     }
//     adc_reading /= num_samples;
//     DEBUG_SERIAL("ADC value : %u", adc_reading);

//     uint32_t voltage = esp_adc_cal_raw_to_voltage(adc_reading, &adc_chars);
//     DEBUG_SERIAL("Measure value : %u mV", voltage);
//     uint16_t vbat = (uint16_t)((VBAT_BATVOLT_R1 + VBAT_BATVOLT_R2) / VBAT_BATVOLT_R2 * (float)voltage);
//     DEBUG_SERIAL("Real value: %u mV", vbat);

//     return vbat;
// }
