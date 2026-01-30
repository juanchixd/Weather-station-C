# ⚡ ESP8266 IoT Weather Node

Firmware optimizado para **ESP8266-01** diseñado para ultra-bajo consumo y alta eficiencia. Implementa drivers I2C escritos desde cero (sin librerías pesadas) para sensores ambientales y un sistema de archivos robusto para configuración dinámica.

![PlatformIO](https://img.shields.io/badge/PlatformIO-Core-orange)
![ESP8266](https://img.shields.io/badge/Chip-ESP8266-red)
![C++](https://img.shields.io/badge/Language-C%2B%2B17-blue)

## 🎯 Características Principales

- **Drivers:** Implementación de los protocolos de comunicación para **BMP280** y **HTU21D** (menor uso de Flash/RAM).
- **Deep Sleep:** Ciclos de trabajo optimizados (despierta -> mide -> envía -> duerme). Autonomía de meses con baterías 18650.
- **Config Portal (Captive Portal):** Si falla la conexión WiFi, levanta un Access Point (`ESP01_Sensor_Config`) para configurar WiFi y API URL vía web.
- **Factory Reset Físico:** Detección de Jumper en boot (Pin RX) para borrado de configuración.
- **Seguridad:** Soporte HTTPS (BearSSL) con validación de API Key.
- **Telemetría de Energía:** Lectura precisa del voltaje de alimentación (VCC) mediante modo ADC interno.

## 🔌 Hardware

### Componentes

- Microcontrolador: **ESP-01 (ESP8266 1MB)**.
- Sensores: **BMP280** (Presión/Temp) y **HTU21D** (Humedad/Temp).
- Energía: 2x Baterías 18650 + Regulador LDO 3.3V + BMS.

### Diagrama de Conexiones (Pinout)

| ESP-01 Pin     | Conexión     | Notas                                     |
| :------------- | :----------- | :---------------------------------------- |
| **VCC**        | Salida 3.3V  | Requiere capacitor 100uF cerca            |
| **GND**        | GND Común    | -                                         |
| **GPIO 0**     | SDA (I2C)    | Pull-up 4.7k requerida                    |
| **GPIO 2**     | SCL (I2C)    | Pull-up 4.7k requerida                    |
| **RX (GPIO3)** | Jumper Reset | Conectar a GND en boot para Factory Reset |
| **RST**        | GPIO 16      | **Puente obligatorio** para Deep Sleep    |

> **⚠️ Nota Crítica:** Para que el Deep Sleep funcione en el ESP-01, se debe soldar un cable fino entre el pin **RST** y el pin **GPIO16** (pata 8 del chip XPD_DCDC).

## 🛠️ Compilación y Carga

Este proyecto utiliza **PlatformIO**.

1.  **Requisitos:**
    - VSCode + extensión PlatformIO.
    - Adaptador USB-TTL (FTDI/CH340).

2.  **Configuración (`platformio.ini`):**

    ```ini
    [env:esp01_1m]
    platform = espressif8266
    board = esp01_1m
    framework = arduino
    board_build.filesystem = littlefs
    monitor_speed = 115200
    ```

3.  **Subir Código:**
    - Conectar **GPIO0 a GND**.
    - Ejecutar "PlatformIO: Upload".
    - Desconectar GPIO0 y reiniciar.

## ⚙️ Configuración Inicial

1.  Al encender por primera vez, el ESP no encontrará WiFi.
2.  Buscar la red WiFi: `ESP01_Sensor_Config`.
3.  Contraseña por defecto: `12345678`.
4.  Ingresar a `http://192.168.4.1`.
5.  Configurar SSID, Password y URL del Backend (ej: `https://midominio.com/api/sensor`).

## 💾 Estructura del Proyecto

- `src/main.cpp`: Lógica principal, máquina de estados y Deep Sleep.
- `src/BMP280.h`: Driver de bajo nivel para lectura y compensación de presión.
- `src/HTU21D.h`: Driver I2C simple para humedad.
- `src/Config.h`: Gestor de LittleFS y Servidor Web de configuración.

## 👤 Autor

**Juan Gonzalez** - _Desarrollador_ - [GitHub](https://github.com/juanchixd) | [LinkedIn](https://www.linkedin.com/in/juanbautistagonzalez/) | [Website](https://juangonzalez.com.ar/)
