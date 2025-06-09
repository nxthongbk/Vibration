#ifndef I2C_COMMS_
#define I2C_COMMS_

#include <Wire.h>
#include "Adafruit_SHTC3.h"
#include <Adafruit_LIS3DH.h>
#include "board.h"

typedef struct
{
    // RMS values
    float Vx_rms;
    float Vy_rms;
    float Vz_rms;
    float Ax_rms;
    float Ay_rms;
    float Az_rms;

    // Peak values
    float Vx_peak;
    float Vy_peak;
    float Vz_peak;
    float Ax_peak;
    float Ay_peak;
    float Az_peak;

    // Vibration frequency
    float xFreq;
    float yFreq;
    float zFreq;

    // SHTC3 values
    float temp;
    float hum;

    // Battery values
    float bat_percent;
    uint16_t vbat;

    // FFT data
    float Ax_raw[NUM_SAMPLE + 1000];
    float Ay_raw[NUM_SAMPLE + 1000];
    float Az_raw[NUM_SAMPLE + 1000];
} DataInfor;

bool shtc3_comms(esp_sleep_wakeup_cause_t wakeup_cause);
bool lis3dh_comms(esp_sleep_wakeup_cause_t wakeup_cause);

void temp_hum_monitoring(DataInfor *info);
void vibration_monitoring(DataInfor *info);
double *imu_calibrate();

#if FTP == 1
    void create_csv_file(unsigned char *buffer);
#endif
void process_fft_single_axis(const float* rawData, float* vReal, float* vImag, float& peakFreq);
void perform_fft(DataInfor *info);
void vibration_calculator(const float* rawData, float& a_rms, float& a_peak, float& v_rms, float& v_peak);
double trapezoidal_integral(float *data, size_t size, float delta_t);

struct BWHighPassFilter {
    float c0, c1, c2;
    float d1, d2;

    float x1 = 0.0f, x2 = 0.0f;
    float y1 = 0.0f, y2 = 0.0f;

    void computeCoefficients(float cutoff_freq, float sampling_rate) {
        float sample_time = 1.0f / sampling_rate;
        float correction_factor = 1.0f;

        cutoff_freq = 1.0f / (2.0f * sample_time) - cutoff_freq;

        float corrected_cutoff_freq = tanf(M_PI * cutoff_freq / sampling_rate) / correction_factor;

        float K1 = sqrtf(2.0f) * corrected_cutoff_freq;
        float K2 = corrected_cutoff_freq * corrected_cutoff_freq;

        float a0 = K2 / (1.0f + K1 + K2);
        float a1 = 2.0f * a0;
        float a2 = a0;

        float K3 = a1 / K2;

        float b1 = -a1 + K3;
        float b2 = 1.0f - a1 - K3;

        c0 = a0;
        c1 = -a1;
        c2 = a2;

        d1 = -b1;
        d2 = b2;
    }

    float process(float x0) {
        float y0 = c0 * x0 + c1 * x1 + c2 * x2 + d1 * y1 + d2 * y2;

        // Update value
        x2 = x1;
        x1 = x0;
        y2 = y1;
        y1 = y0;

        return y0;
    }

    void reset() {
        x1 = x2 = y1 = y2 = 0.0f;
    }
};



extern Adafruit_SHTC3 shtc3;
extern Adafruit_LIS3DH lis3dh;
extern DataInfor data_info;

#endif /* I2C_COMMS_ */
