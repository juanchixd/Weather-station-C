#ifndef HTU21D_H
#define HTU21D_H

#include <Arduino.h>
#include <Wire.h>

#define HTU21D_ADDR 0x40

class HTU21D_Driver
{
public:
    void begin()
    {
        // No requiere inicialización especial más que el Wire.begin() en el main
    }

    float readTemperature()
    {
        Wire.beginTransmission(HTU21D_ADDR);
        Wire.write(0xF3); // Trigger Temp Measure (No Hold master)
        Wire.endTransmission();

        delay(55); // Tiempo de conversión (~50ms)

        if (Wire.requestFrom(HTU21D_ADDR, 3) == 3)
        {
            uint16_t raw = Wire.read() << 8;
            raw |= Wire.read();
            uint8_t crc = Wire.read(); // Leo checksum para vaciar buffer, aunque no lo valido aca

            raw &= 0xFFFC; // Limpio los bits de estado
            return -46.85 + (175.72 * raw / 65536.0);
        }
        return -999.0; // Error
    }

    float readHumidity()
    {
        Wire.beginTransmission(HTU21D_ADDR);
        Wire.write(0xF5); // Trigger Hum Measure (No Hold master)
        Wire.endTransmission();

        delay(20); // Tiempo de conversión

        if (Wire.requestFrom(HTU21D_ADDR, 3) == 3)
        {
            uint16_t raw = Wire.read() << 8;
            raw |= Wire.read();
            Wire.read(); // CRC

            raw &= 0xFFFC;
            return -6.0 + (125.0 * raw / 65536.0);
        }
        return -999.0; // Error
    }
};

#endif