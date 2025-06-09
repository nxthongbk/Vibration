#include "sensor_comms.h"
#include "config.h"
#include "arduinoFFT.h"
#include <SimpleKalmanFilter.h>

constexpr float DELTA = 1.0f / FREQUENCY;
constexpr float samplingFrequency = FREQUENCY;
constexpr float G_TO_MM_S2 = SENSORS_GRAVITY_EARTH * 1000.0f; // mm/s²
const uint16_t interval = round(1.0f / FREQUENCY * 1000000);

// SimpleKalmanFilter kalmanX(0.7, 0.2, 0.005);
// SimpleKalmanFilter kalmanY(0.7, 0.2, 0.005);
// SimpleKalmanFilter kalmanZ(0.9, 0.4, 0.005);

bool shtc3_comms(esp_sleep_wakeup_cause_t wakeup_cause)
{
    bool sht_init = shtc3.begin(wakeup_cause);
    return sht_init;
}

bool lis3dh_comms(esp_sleep_wakeup_cause_t wakeup_cause)
{
    if (!lis3dh.begin())
    {
        return false;
    }

    if (wakeup_cause == ESP_SLEEP_WAKEUP_UNDEFINED)
    {
        lis3dh.init();
        lis3dh.setBlockDataUpdate(true);
        lis3dh.setRange(LIS3DH_RANGE_4_G);
        switch (lis3dh.getRange()) {
            case LIS3DH_RANGE_2_G: DEBUG_SERIAL("Range +-2g"); break;
            case LIS3DH_RANGE_4_G: DEBUG_SERIAL("Range +-4g"); break;
            case LIS3DH_RANGE_8_G: DEBUG_SERIAL("Range +-8g"); break;
            case LIS3DH_RANGE_16_G: DEBUG_SERIAL("Range +-16g"); break;
        }
        lis3dh.setPerformanceMode(LIS3DH_MODE_LOW_POWER);
        switch (lis3dh.getPerformanceMode()) {
            case LIS3DH_MODE_NORMAL: DEBUG_SERIAL("Mode: Normal 10bit"); break;
            case LIS3DH_MODE_LOW_POWER: DEBUG_SERIAL("Mode: Low Power 8bit"); break;
            case LIS3DH_MODE_HIGH_RESOLUTION: DEBUG_SERIAL("Mode: High Resolution 12bit"); break;
        }
        lis3dh.setDataRate(LIS3DH_DATARATE_LOWPOWER_5KHZ);
        switch (lis3dh.getDataRate()) {
            case LIS3DH_DATARATE_1_HZ: DEBUG_SERIAL("DR: 1 Hz"); break;
            case LIS3DH_DATARATE_10_HZ: DEBUG_SERIAL("DR: 10 Hz"); break;
            case LIS3DH_DATARATE_25_HZ: DEBUG_SERIAL("DR: 25 Hz"); break;
            case LIS3DH_DATARATE_50_HZ: DEBUG_SERIAL("DR: 50 Hz"); break;
            case LIS3DH_DATARATE_100_HZ: DEBUG_SERIAL("DR: 100 Hz"); break;
            case LIS3DH_DATARATE_200_HZ: DEBUG_SERIAL("DR: 200 Hz"); break;
            case LIS3DH_DATARATE_400_HZ: DEBUG_SERIAL("DR: 400 Hz"); break;
            case LIS3DH_DATARATE_LOWPOWER_5KHZ: DEBUG_SERIAL("DR: 5 Khz Low Power"); break;
            case LIS3DH_DATARATE_LOWPOWER_1K6HZ: DEBUG_SERIAL("DR: 1.6 Khz Low Power"); break;
        }
        lis3dh.enableHpFilter(true);
        lis3dh.setHFMode(LIS3DH_HP_FILTER_MODE_2);
        switch (lis3dh.getHFMode()) {
            case LIS3DH_HP_FILTER_MODE_0: DEBUG_SERIAL("HF mode: Normal mode (reset by reading REFERENCE)"); break;
            case LIS3DH_HP_FILTER_MODE_1: DEBUG_SERIAL("HF mode: Reference signal for filtering"); break;
            case LIS3DH_HP_FILTER_MODE_2: DEBUG_SERIAL("HF mode: Normal mode"); break;
            case LIS3DH_HP_FILTER_MODE_3: DEBUG_SERIAL("HF mode: Autoreset on interrupt event"); break;
        }
        lis3dh.setCutoffFreqHF(LIS3DH_ODR_5KHZ_HPCF_12Hz);
        switch (lis3dh.getCutoffFreqHF()) {
            case LIS3DH_ODR_5KHZ_HPCF_12Hz: DEBUG_SERIAL("HF Cutoff-Frequency: 12 Hz"); break;
            case LIS3DH_ODR_5KHZ_HPCF_25Hz: DEBUG_SERIAL("HF Cutoff-Frequency: 25 Hz"); break;
            case LIS3DH_ODR_5KHZ_HPCF_50Hz: DEBUG_SERIAL("HF Cutoff-Frequency: 50 Hz"); break;
            case LIS3DH_ODR_5KHZ_HPCF_100Hz: DEBUG_SERIAL("HF Cutoff-Frequency: 100 Hz"); break;
        }
        lis3dh.setMotionInterrupt(320);
    }
    lis3dh.readRegisters();

    return true;
}

void temp_hum_monitoring(DataInfor *info)
{
    sensors_event_t humidity, temp;
    shtc3.getEvent(&humidity, &temp);

    DEBUG_SERIAL("----------------------------T&H--------------------------");
    DEBUG_SERIAL("Temperature: %.2f \xC2\xB0""C", temp.temperature); // °C: \xC2\xB0
    DEBUG_SERIAL("Humidity:    %.2f %% rH", humidity.relative_humidity);
    DEBUG_SERIAL("---------------------------------------------------------");

    info->temp = temp.temperature;
    info->hum  = humidity.relative_humidity;
}

void vibration_monitoring(DataInfor *info)
{
    float bias_x = SvConfig.accelX / 1000.0f; // g-force unit
    float bias_y = SvConfig.accelY / 1000.0f;
    float bias_z = SvConfig.accelZ / 1000.0f;

    DEBUG_SERIAL("Motion: %s", lis3dh.motionDetect() ? "yes" : "no");

    DEBUG_SERIAL("Start get %d SAMPLE", NUM_SAMPLE);
    int64_t total_time_start = esp_timer_get_time();
    for (uint16_t i = 0; i < NUM_SAMPLE; i++)
    {
        uint64_t _start_us = esp_timer_get_time();
        lis3dh.read();

        // Remove DC offset and apply Kalman filter
        info->Ax_raw[i] = lis3dh.x_g - bias_x;
        info->Ay_raw[i] = lis3dh.y_g - bias_y;
        info->Az_raw[i] = lis3dh.z_g - bias_z;

        while (i < (NUM_SAMPLE - 1))
        {
            int64_t elapsed_time = esp_timer_get_time() - _start_us;
            if (elapsed_time >= interval)
            {
                break;
            }

            my_delay_us(1);
        }
    }
    int64_t total_time_end = esp_timer_get_time();
    DEBUG_SERIAL("End get SAMPLE, total time taken: %lld", total_time_end - total_time_start);

    motion = lis3dh.motionDetect();
    DEBUG_SERIAL("Motion: %s", motion ? "yes" : "no");

    // Apply ButterWorth high-pass filter
    BWHighPassFilter filterX;
    BWHighPassFilter filterY;
    BWHighPassFilter filterZ;
    filterX.computeCoefficients(10.0, samplingFrequency);
    filterY.computeCoefficients(10.0, samplingFrequency);
    filterZ.computeCoefficients(10.0, samplingFrequency);
    for (int i = 0; i < NUM_SAMPLE; ++i)
    {
        info->Ax_raw[i] = filterX.process(info->Ax_raw[i]);
        info->Ay_raw[i] = filterY.process(info->Ay_raw[i]);
        info->Az_raw[i] = filterZ.process(info->Az_raw[i]);
    }
    filterX.reset();
    filterY.reset();
    filterZ.reset();
}

double *imu_calibrate()
{
    double *calib_info = new double[3]{0.0f, 0.0f, 0.0f};

    for (uint16_t i = 0; i < NUM_CALIB_SAMPLE; i++)
    {
        uint64_t _start_us = esp_timer_get_time();
        lis3dh.read();
        calib_info[0] += lis3dh.x_g;
        calib_info[1] += lis3dh.y_g;
        calib_info[2] += lis3dh.z_g;

        int64_t elapsed_time;
        while (i < (NUM_CALIB_SAMPLE - 1))
        {
            elapsed_time = esp_timer_get_time() - _start_us;
            if (elapsed_time >= interval)
                break;

            my_delay_us(1);
        }
    }
    calib_info[0] /= NUM_CALIB_SAMPLE;
    calib_info[1] /= NUM_CALIB_SAMPLE;
    calib_info[2] /= NUM_CALIB_SAMPLE;
    DEBUG_SERIAL("Accelerometer X calib: %.3f g", calib_info[0]);
    DEBUG_SERIAL("Accelerometer Y calib: %.3f g", calib_info[1]);
    DEBUG_SERIAL("Accelerometer Z calib: %.3f g", calib_info[2]);

    return calib_info;
}

#if FTP == 1
    void create_csv_file(unsigned char *buffer)
    {
        DEBUG_SERIAL("Start creating csv file...");
        unsigned char lineBuffer[32];
        snprintf((char *)lineBuffer, sizeof(lineBuffer),
        "acceleration_x,acceleration_y,acceleration_z\r\n");
        strcat((char *)buffer, (char *)lineBuffer);

        // update_kalman_filter();
        vibration_monitoring(&data_info);

        for (uint16_t i = 0; i < NUM_SAMPLE; i++)
        {
            snprintf((char *)lineBuffer, sizeof(lineBuffer),
                "%.6f,%.6f,%.6f\r\n",
                data_info.Ax_raw[i],
                data_info.Ay_raw[i],
                data_info.Az_raw[i]);
            strcat((char *)buffer, (char *)lineBuffer);
        }
        DEBUG_SERIAL("Finish creating csv file.");
    }
#endif

void process_fft_single_axis(const float* rawData, float* vReal, float* vImag, float& peakFreq)
{
    memcpy(vReal, rawData, NUM_SAMPLE * sizeof(float));
    memset(vImag, 0, NUM_SAMPLE * sizeof(float));

    ArduinoFFT<float> fft(vReal, vImag, NUM_SAMPLE, samplingFrequency, true);
    fft.windowing(FFTWindow::Hamming, FFTDirection::Forward);
    fft.compute(FFTDirection::Forward);
    fft.complexToMagnitude();
    fft.majorPeak(&peakFreq, NULL);
}

void perform_fft(DataInfor* info)
{
    float* vReal = static_cast<float*>(malloc(NUM_SAMPLE * sizeof(float)));
    float* vImag = static_cast<float*>(calloc(NUM_SAMPLE, sizeof(float)));

    if (!vReal || !vImag)
    {
        DEBUG_SERIAL("Failed to allocate memory for FFT!");
        if(vReal) free(vReal);
        if(vImag) free(vImag);
        return;
    }

    // X Axis
    process_fft_single_axis(info->Ax_raw, vReal, vImag, info->xFreq);
    // Y Axis
    process_fft_single_axis(info->Ay_raw, vReal, vImag, info->yFreq);
    // Z Axis
    process_fft_single_axis(info->Az_raw, vReal, vImag, info->zFreq);

    free(vReal);
    free(vImag);

    DEBUG_SERIAL("--------------------- FFT ----------------------");
    DEBUG_SERIAL("Fx: %.1f Hz", info->xFreq);
    DEBUG_SERIAL("Fy: %.1f Hz", info->yFreq);
    DEBUG_SERIAL("Fz: %.1f Hz", info->zFreq);
    DEBUG_SERIAL("------------------------------------------------");
}

void vibration_calculator(const float* rawData, float& a_rms, float& a_peak, float& v_rms, float& v_peak)
{
    float acc_sum_sq = 0.0f;
    a_peak = 0.0f;
    v_peak = 0.0f;
    // float acc_max = -FLT_MAX;
    // float acc_min = FLT_MAX;

    int position;

    for (int i = 0; i < NUM_SAMPLE; ++i)
    {
        float acc = fabsf(rawData[i]);
        acc_sum_sq += acc * acc;
        if (acc > a_peak)
        {
            a_peak = acc;
            position = i;
        }
        // if (acc > acc_max) acc_max = acc;
        // if (acc < acc_min) acc_min = acc;
    }

    a_rms = sqrtf(acc_sum_sq / NUM_SAMPLE);
    // float a_pp = acc_max - acc_min; // peak-peak

    float v_prev = 0.0f;
    float v_sum_sq = 0.0f;
    // float v_max = -FLT_MAX;
    // float v_min = FLT_MAX;

    for (int i = 1; i < NUM_SAMPLE; ++i)
    {
        float a1 = rawData[i - 1] * G_TO_MM_S2;
        float a2 = rawData[i] * G_TO_MM_S2;
        float v_curr = v_prev + 0.5f * (a1 + a2) * DELTA;

        v_sum_sq += v_curr * v_curr;
        // if (v_curr > v_max) v_max = v_curr;
        // if (v_curr < v_min) v_min = v_curr;

        v_prev = v_curr;
        if (fabsf(v_curr) > v_peak) v_peak = fabsf(v_curr);
    }

    v_rms = sqrtf(v_sum_sq / NUM_SAMPLE);
    // float v_pp = v_max - v_min; // peak-peak
}

double trapezoidal_integral(float *data, size_t size, float delta_t)
{
    double integral = 0.0;
    for (size_t i = 0; i < size - 1; ++i)
    {
        integral += 0.5 * (data[i] + data[i + 1]) * delta_t;
    }
    return integral;
}

Adafruit_SHTC3 shtc3 = Adafruit_SHTC3();
Adafruit_LIS3DH lis3dh = Adafruit_LIS3DH(SPI_CS_PIN, SPI_SDI_PIN, SPI_SDO_PIN, SPI_SCK_PIN, SPI_FREQ);