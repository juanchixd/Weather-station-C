#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include "BMP280.h"
#include "HTU21D.h"
#include "Config.h"

// --- CONFIGURACIÓN ---
const int SLEEP_MINUTES = 10;
const char *API_KEY = "LA_MAS_SEGURA_DE_JUANCHIXD"; // No usada en este ejemplo

// Objetos de sensores
BMP280_Driver bmp;
HTU21D_Driver htu;
WiFiClientSecure client;
HTTPClient http;
ConfigManager configManager;
ADC_MODE(ADC_VCC); // Medir voltaje de la batería

void goToSleep()
{
  Serial.println("Entrando en Deep Sleep...");
  // Tiempo en microsegundos (Minutos * 60 * 1000 * 1000)
  ESP.deepSleep(SLEEP_MINUTES * 60e6);
}

void setup()
{
  // Inicializo Serial para debug
  Serial.begin(115200);
  Serial.println("\n--- Iniciando ESP8266 ---");

  // Inicializo I2C manualmente en GPIO0 (SDA) y GPIO2 (SCL)
  Wire.begin(0, 2);

  // Inicializo sensores
  htu.begin();
  if (!bmp.begin())
  {
    Serial.println("Error: BMP280 no encontrado.");
  }

  // Cargar configuración guardada
  configManager.begin();

  // Validar si hay data para conectarse
  if (!configManager.config.valid || configManager.config.ssid == "")
  {
    Serial.println("No hay configuración WiFi válida. Iniciar portal de configuración.");
    configManager.startConfigPortal(); // Hasta que no se configure no sigue
  }
  // Intentando conectar a WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(configManager.config.ssid, configManager.config.pass);

  Serial.print("Conectando a:");
  Serial.print(configManager.config.ssid);

  int retries = 0;
  // Intenta conectar por 10 segundos
  while (WiFi.status() != WL_CONNECTED && retries < 20)
  {
    delay(500);
    Serial.print(".");
    Serial.print(WiFi.status());
    retries++;
  }

  // Si falla la conexión -> iniciar portal de configuración Modo AP
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.print("\nFallo WiFi. Codigo de error: ");
    Serial.println(WiFi.status());
    Serial.println(" (1=No SSID, 4=Fallo Gral, 6=Pass Incorrecta)");

    Serial.println("\nIniciando Modo Configuración.");
    configManager.startConfigPortal(); // Se queda aquí hasta que reconfigurar
  }

  Serial.println("\nWiFi Conectado!");

  client.setInsecure();

  // --- LECTURA DE DATOS ---
  float temp_htu = htu.readTemperature();
  float hum_htu = htu.readHumidity();
  float pres_bmp = bmp.readPressure();
  float temp_bmp = bmp.readTemperature(); // Opcional, para comparar temperaturas
  float vbat = ESP.getVcc() / 1000.0;     // Voltaje de la batería en Volts

  Serial.printf("HTU -> T: %.2f, H: %.2f\n", temp_htu, hum_htu);
  Serial.printf("BMP -> T: %.2f, P: %.2f\n", temp_bmp, pres_bmp);
  Serial.printf("VBAT: %.2f V\n", vbat);

  // --- VALIDACIÓN ---
  // Ejemplo: La humedad debe estar entre 0 y 100, y la temperatura ser "razonable"
  bool dataValid = true;
  if (hum_htu < 0 || hum_htu > 100)
    dataValid = false;
  if (temp_htu < -40 || temp_htu > 85)
    dataValid = false;
  if (pres_bmp < 800 || pres_bmp > 1200)
    dataValid = false; // hPa normales

  if (dataValid)
  {
    // Usar la URL configurada
    String url = configManager.config.apiUrl;
    if (url.length() > 5)
    {
      Serial.print("Enviando datos a: ");
      Serial.println(url);
      if (http.begin(client, url))
      {
        http.addHeader("Content-Type", "application/json");

        http.addHeader("X-API-KEY", API_KEY); // Ejemplo de header adicional

        String json = "{\"temp\":" + String(temp_htu) +
                      ",\"hum\":" + String(hum_htu) +
                      ",\"pres\":" + String(pres_bmp) +
                      ",\"vbat\":" + String(vbat) + "}";

        int code = http.POST(json);
        if (code > 0)
        {
          Serial.printf("POST a %s -> Codigo: %d\n", url.c_str(), code);
          String response = http.getString();
          Serial.println("Respuesta: " + response);
        }
        else
        {
          Serial.printf("POST a %s -> Codigo: %d\n", url.c_str(), code);
        }
        http.end();
      }
      else
      {
        Serial.println("Error al iniciar HTTPClient.");
      }
    }

    // ---  DORMIR ---
    goToSleep();
  }
}

void loop()
{
  // El loop queda vacío porque uso Deep Sleep
}
