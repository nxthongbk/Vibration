function Decode(fPort, bytes, variables)
{
    var batRaw   = (bytes[1] << 8) | bytes[0];

    var accX_Raw = (bytes[3] << 8) | bytes[2];
    var accY_Raw = (bytes[5] << 8) | bytes[4];
    var accZ_Raw = (bytes[7] << 8) | bytes[6];

    var tempRaw  = (bytes[9] << 8) | bytes[8];
    var humRaw   = (bytes[11] << 8) | bytes[10];

    var version = (bytes[12]) & 0x0f;
    var event   = ((bytes[12]) & 0xf0) >> 4;
    
    var velocityX_Raw = (bytes[14] << 8) | bytes[13];
    var velocityY_Raw = (bytes[16] << 8) | bytes[15];
    var velocityZ_Raw = (bytes[18] << 8) | bytes[17];
    
    var velocityX_AVG = (bytes[20] << 8) | bytes[19];
    var velocityY_AVG = (bytes[22] << 8) | bytes[21];
    var velocityZ_AVG = (bytes[24] << 8) | bytes[23];
    
    var accX_AVG = (bytes[26] << 8) | bytes[25];
    var accY_AVG = (bytes[28] << 8) | bytes[27];
    var accZ_AVG = (bytes[30] << 8) | bytes[29];

    var V_RMS_Raw = (bytes[32] << 8) | bytes[31];
    var A_RMS_Raw = (bytes[34] << 8) | bytes[33];
    

    var bat_value  = ((batRaw & 0xffff) / 1000).toFixed(3);
    var accX_value = toSignedInt16(accX_Raw) / 1000;
    var accY_value = toSignedInt16(accY_Raw) / 1000;
    var accZ_value = toSignedInt16(accZ_Raw) / 1000;
    var temp_value = toSignedInt16(tempRaw) / 100;
    var hum_value  = (humRaw & 0xffff) / 100;

    var accX_avg_value = toSignedInt16(accX_AVG) / 1000;
    var accY_avg_value = toSignedInt16(accY_AVG) / 1000;
    var accZ_avg_value = toSignedInt16(accZ_AVG) / 1000;

    var vX_value = toSignedInt16(velocityX_Raw) / 100;
    var vY_value = toSignedInt16(velocityY_Raw) / 100;
    var vZ_value = toSignedInt16(velocityZ_Raw) / 100;

    var vX_avg_value = toSignedInt16(velocityX_AVG) / 100;
    var vY_avg_value = toSignedInt16(velocityY_AVG) / 100;
    var vZ_avg_value = toSignedInt16(velocityZ_AVG) / 100;

    var v_rms = toSignedInt16(V_RMS_Raw) / 100;
    var a_rms = toSignedInt16(A_RMS_Raw) / 1000;

    var eventStr = "Unknown";
    if (event === 1)
        eventStr = "Emergency";
    if (event === 2)
        eventStr = "Periodic";
    if (event === 3)
        eventStr = "In Motion";
    if (event === 4)
        eventStr = "Free Fall";
    if (event === 7)
        eventStr = "In Motion + Free Fall";

    return {
        batV: bat_value,
        imu_latest_X: accX_value,
        imu_latest_Y: accY_value,
        imu_latest_Z: accZ_value,
        imu_avg_X: accX_avg_value,
        imu_avg_Y: accY_avg_value,
        imu_avg_Z: accZ_avg_value,
        sht_temperature: temp_value,
        sht_humidity: hum_value,
        version: version,
        event: eventStr,
        velocity_latest_X: vX_value,
        velocity_latest_Y: vY_value,
        velocity_latest_Z: vZ_value,
        velocity_avg_X: vX_avg_value,
        velocity_avg_Y: vY_avg_value,
        velocity_avg_Z: vZ_avg_value,
        imu_avg_rms: a_rms,
        velocity_avg_rms: v_rms,
    };
}

function toSignedInt16(value) {
    if ((value & 0x8000) !== 0) {
        value = (value & 0xFFFF) - 0x10000;
    }

    return value;
}

function toSignedInt32(value) {
    return (value >>> 0) | 0;
}