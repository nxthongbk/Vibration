#include <Arduino.h>

#define LS_BATVOLT_PIN PB3
#define LS_ADC_AREF 3.3f
#define LS_BATVOLT_R1 1.0f
#define LS_BATVOLT_R2 1.5f

uint16_t voltageADC;
uint16_t voltage;

int batt_handle(SERIAL_PORT port, char *cmd, stParam *param) 
{
    if (param->argc == 1 && !strcmp(param->argv[0], "?")) 
    {
        voltageADC = (uint16_t)analogRead(LS_BATVOLT_PIN);
        voltage = (uint16_t)((LS_ADC_AREF / 4.096) * (LS_BATVOLT_R1 + LS_BATVOLT_R2) / LS_BATVOLT_R2 * (float)voltageADC);
        Serial.print(cmd);
        Serial.print("=");
        Serial.println(voltage);
    }
    else 
    {
        return AT_PARAM_ERROR;
    }
    return AT_OK;
}

void setup()
{
    analogReadResolution(12);
    api.system.atMode.add((char *)"VBAT", (char *)"This command reads the battery voltage value attached to pin PB3.", (char *)"VBAT", batt_handle, RAK_ATCMD_PERM_READ);
}

void loop()
{
}
