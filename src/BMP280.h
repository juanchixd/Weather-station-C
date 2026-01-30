#ifndef BMP280_H
#define BMP280_H

#include <Arduino.h>
#include <Wire.h>

#define BMP280_ADDR 0x76 // O 0x77, depende del módulo (normalmente 0x76 si SDO a GND)

class BMP280_Driver
{
    // Variables de calibración (tomadas del datasheet)
    uint16_t dig_T1;
    int16_t dig_T2, dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
    int32_t t_fine;

public:
    bool begin()
    {
        Wire.beginTransmission(BMP280_ADDR);
        Wire.write(0xD0); // Chip ID Register
        Wire.endTransmission();
        Wire.requestFrom(BMP280_ADDR, 1);
        if (Wire.read() != 0x58)
            return false; // ID del BMP280 debe ser 0x58

        readCalibrationData();

        // Configuración: Normal mode, Temp oversampling x2, Pres oversampling x16, Standby 500ms
        // Escribo en registro 0xF4 (ctrl_meas) y 0xF5 (config)

        Wire.beginTransmission(BMP280_ADDR);
        Wire.write(0xF4);
        Wire.write(0x27); // 001 (osrs_t x1 16bit (0.0050C)) 011 (osrs_p x4) 11 (Normal mode) -> Ajustar según necesidad
        Wire.endTransmission();

        return true;
    }

    void readCalibrationData()
    {
        // Leemos desde 0x88, 24 bytes de calibración
        Wire.beginTransmission(BMP280_ADDR);
        Wire.write(0x88);
        Wire.endTransmission();
        Wire.requestFrom(BMP280_ADDR, 24);

        dig_T1 = Wire.read() | (Wire.read() << 8);
        dig_T2 = Wire.read() | (Wire.read() << 8);
        dig_T3 = Wire.read() | (Wire.read() << 8);
        dig_P1 = Wire.read() | (Wire.read() << 8);
        dig_P2 = Wire.read() | (Wire.read() << 8);
        dig_P3 = Wire.read() | (Wire.read() << 8);
        dig_P4 = Wire.read() | (Wire.read() << 8);
        dig_P5 = Wire.read() | (Wire.read() << 8);
        dig_P6 = Wire.read() | (Wire.read() << 8);
        dig_P7 = Wire.read() | (Wire.read() << 8);
        dig_P8 = Wire.read() | (Wire.read() << 8);
        dig_P9 = Wire.read() | (Wire.read() << 8);
    }

    float readPressure()
    {
        // Para leer presión correcta, primero hay que calcular la temperatura (t_fine)
        readTemperature();

        Wire.beginTransmission(BMP280_ADDR);
        Wire.write(0xF7); // Inicio de datos raw (press_msb)
        Wire.endTransmission();
        Wire.requestFrom(BMP280_ADDR, 3); // Solo leo la presion aca (3 bytes)

        int32_t adc_P = (Wire.read() << 12) | (Wire.read() << 4) | (Wire.read() >> 4);

        // Algoritmo de compensación del Datasheet Bosch
        int64_t var1, var2, p;
        var1 = ((int64_t)t_fine) - 128000;
        var2 = var1 * var1 * (int64_t)dig_P6;
        var2 = var2 + ((var1 * (int64_t)dig_P5) << 17);
        var2 = var2 + (((int64_t)dig_P4) << 35);
        var1 = ((var1 * var1 * (int64_t)dig_P3) >> 8) + ((var1 * (int64_t)dig_P2) << 12);
        var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)dig_P1) >> 33;

        if (var1 == 0)
            return 0; // Evitar división por cero

        p = 1048576 - adc_P;
        p = (((p << 31) - var2) * 3125) / var1;
        var1 = (((int64_t)dig_P9) * (p >> 13) * (p >> 13)) >> 25;
        var2 = (((int64_t)dig_P8) * p) >> 19;
        p = ((p + var1 + var2) >> 8) + (((int64_t)dig_P7) << 4);

        return (float)p / 256.0 / 100.0; // hPa
    }

    float readTemperature()
    {
        Wire.beginTransmission(BMP280_ADDR);
        Wire.write(0xFA); // Temp registers
        Wire.endTransmission();
        Wire.requestFrom(BMP280_ADDR, 3);

        int32_t adc_T = (Wire.read() << 12) | (Wire.read() << 4) | (Wire.read() >> 4);

        int32_t var1, var2;
        var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
        var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
        t_fine = var1 + var2;
        float T = (t_fine * 5 + 128) >> 8;
        return T / 100.0;
    }
};

#endif