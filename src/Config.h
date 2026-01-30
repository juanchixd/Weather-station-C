#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <LittleFS.h>
#include <ESP8266WebServer.h>

struct UserConfig
{
    String ssid;
    String pass;
    String apiUrl;
    bool valid;
};

class ConfigManager
{
    ESP8266WebServer *server;

public:
    UserConfig config;

    void begin()
    {
        if (!LittleFS.begin())
        {
            Serial.println("Fallo al montar LittleFS");
            return;
        }

        pinMode(3, INPUT_PULLUP); // GPIO3 para resetear configuración
        if (digitalRead(3) == LOW)
        {
            Serial.println("Botón de reset presionado. Borrando configuración...");
            performFactoryReset();
        }

        loadConfig();
    }

    void performFactoryReset()
    {
        pinMode(LED_BUILTIN, OUTPUT);

        for (int i = 0; i < 5; i++)
        {
            digitalWrite(LED_BUILTIN, LOW);
            delay(200);
            digitalWrite(LED_BUILTIN, HIGH);
            delay(200);
        }

        Serial.begin(115200);
        Serial.println("\n DETECTED FACTORY RESET");
        Serial.println("Borrando configuración...");

        if (LittleFS.exists("/config.txt"))
        {
            LittleFS.remove("/config.txt");
            Serial.println("Configuración borrada.");
        }
        config = UserConfig(); // Reseteo estructura
        delay(1000);
        ESP.restart();
    }

    void loadConfig()
    {
        if (!LittleFS.exists("/config.txt"))
        {
            config.valid = false;
            return;
        }

        File f = LittleFS.open("/config.txt", "r");
        if (!f)
        {
            config.valid = false;
            return;
        }

        // Leo linea por linea: 1.SSID, 2.Pass, 3.URL
        config.ssid = f.readStringUntil('\n');
        config.pass = f.readStringUntil('\n');
        config.apiUrl = f.readStringUntil('\n');

        // Limpio caracteres invisibles (retorno de carro)
        config.ssid.trim();
        config.pass.trim();
        config.apiUrl.trim();

        f.close();
        config.valid = true;
        Serial.println("Configuracion cargada: " + config.ssid);
    }

    void saveConfig(String s, String p, String u)
    {
        File f = LittleFS.open("/config.txt", "w");
        if (!f)
            return;

        f.println(s);
        f.println(p);
        f.println(u);
        f.close();
        Serial.println("Configuracion guardada.");
    }

    // Esta función bloquea el flujo y se queda en un bucle esperando configuración
    void startConfigPortal()
    {
        Serial.println("Iniciando Modo AP para Configuración...");

        // Configurar AP
        WiFi.mode(WIFI_AP);
        WiFi.softAP("ESP01_Sensor_Config", "12345678"); // Nombre y pass de la red que se crea

        Serial.print("IP del AP: ");
        Serial.println(WiFi.softAPIP());

        server = new ESP8266WebServer(80);

        // Mostrar Formulario HTML
        server->on("/", HTTP_GET, [this]()
                   {
    String html = R"raw(
    <!DOCTYPE html>
    <html lang="es">
    <head>
        <meta charset="UTF-8">
        <meta name="viewport" content="width=device-width, initial-scale=1.0">
        <title>Configuración Dispositivo</title>
        <style>
            /* --- Estilos Generales --- */
            body {
                font-family: 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
                background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
                display: flex;
                justify-content: center;
                align-items: center;
                min-height: 100vh;
                margin: 0;
            }
            .card {
                background: white;
                padding: 2.5rem;
                border-radius: 20px;
                box-shadow: 0 15px 35px rgba(0,0,0,0.2);
                width: 90%;
                max-width: 400px;
                text-align: center;
            }
            h2 { color: #333; margin-bottom: 1.5rem; font-weight: 700; }
            
            /* --- Inputs y Labels --- */
            .input-group { text-align: left; margin-bottom: 1.2rem; }
            label {
                display: block;
                font-size: 0.85rem;
                color: #555;
                margin-bottom: 0.4rem;
                font-weight: 600;
                letter-spacing: 0.5px;
            }
            
            /* --- Contenedor especial para el Password --- */
            .password-wrapper {
                position: relative;
                display: flex;
                align-items: center;
            }
            
            /* Estilo común para inputs */
            input[type="text"], input[type="password"] {
                width: 100%;
                padding: 12px 15px;
                border: 2px solid #e0e0e0;
                border-radius: 10px;
                box-sizing: border-box;
                font-size: 1rem;
                transition: all 0.3s ease;
                background: #f9f9f9;
            }
            input:focus {
                border-color: #764ba2;
                background: #fff;
                outline: none;
                box-shadow: 0 0 0 4px rgba(118, 75, 162, 0.1);
            }

            /* --- Estilo del Ojito --- */
            .toggle-icon {
                position: absolute;
                right: 15px;
                cursor: pointer;
                color: #888;
                display: flex;
                align-items: center;
                transition: color 0.3s;
            }
            .toggle-icon:hover { color: #764ba2; }
            .toggle-icon svg { width: 20px; height: 20px; }

            /* --- Botón --- */
            button {
                width: 100%;
                padding: 14px;
                background: linear-gradient(to right, #764ba2, #667eea);
                color: white;
                border: none;
                border-radius: 10px;
                font-size: 1rem;
                font-weight: bold;
                cursor: pointer;
                transition: transform 0.2s, box-shadow 0.2s;
                margin-top: 15px;
                text-transform: uppercase;
                letter-spacing: 1px;
            }
            button:hover {
                transform: translateY(-2px);
                box-shadow: 0 5px 15px rgba(118, 75, 162, 0.3);
            }
            button:active { transform: scale(0.98); }
            
            .footer { margin-top: 25px; font-size: 0.75rem; color: #aaa; }
        </style>
    </head>
    <body>
        <div class="card">
            <h2>⚙️ Configuración</h2>
            <form action="/save" method="POST">
                
                <div class="input-group">
                    <label>Nombre de Red (SSID)</label>
                    <input type="text" name="ssid" value="%SSID%" placeholder="Mi WiFi">
                </div>

                <div class="input-group">
                    <label>Contraseña WiFi</label>
                    <div class="password-wrapper">
                        <input type="password" id="passInput" name="pass" value="%PASS%" placeholder="********" style="padding-right: 45px;">
                        
                        <span class="toggle-icon" onclick="togglePass()">
                            <svg fill="none" stroke="currentColor" viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg">
                                <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M15 12a3 3 0 11-6 0 3 3 0 016 0z"></path>
                                <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M2.458 12C3.732 7.943 7.523 5 12 5c4.478 0 8.268 2.943 9.542 7-1.274 4.057-5.064 7-9.542 7-4.477 0-8.268-2.943-9.542-7z"></path>
                            </svg>
                        </span>
                    </div>
                </div>

                <div class="input-group">
                    <label>Servidor API</label>
                    <input type="text" name="url" value="%URL%" placeholder="http://api.ejemplo.com">
                </div>

                <button type="submit">Guardar Configuración</button>
            </form>
            <div class="footer">IoT Device Manager v2.0</div>
        </div>

        <script>
            function togglePass() {
                var x = document.getElementById("passInput");
                var icon = document.querySelector(".toggle-icon");
                
                if (x.type === "password") {
                    x.type = "text";
                    // Cambiar color para indicar activo
                    icon.style.color = "#764ba2"; 
                } else {
                    x.type = "password";
                    // Volver al color original
                    icon.style.color = "#888"; 
                }
            }
        </script>
    </body>
    </html>
    )raw";

    // Reemplazo de variables
    html.replace("%SSID%", config.ssid);
    html.replace("%PASS%", config.pass);
    html.replace("%URL%", config.apiUrl);

    server->send(200, "text/html", html); });

        // Guardar datos (Página de éxito y reinicio)
        server->on("/save", HTTP_POST, [this]()
                   {
    String n_ssid = server->arg("ssid");
    String n_pass = server->arg("pass");
    String n_url = server->arg("url");
    
    if (n_ssid.length() > 0) {
        saveConfig(n_ssid, n_pass, n_url);
        
        String successHtml = R"raw(
            <!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>
            <style>
                body{font-family:sans-serif;background:#e8f5e9;display:flex;justify-content:center;align-items:center;height:100vh;text-align:center;color:#2e7d32}
                .box{background:white;padding:30px;border-radius:15px;box-shadow:0 4px 15px rgba(0,0,0,0.1)}
            </style></head>
            <body><div class='box'><h1>✅ Guardado!</h1><p>Reiniciando sistema...</p></div></body></html>
        )raw";
        
        server->send(200, "text/html", successHtml);
        delay(1000);
        ESP.restart();
    } else {
        server->send(400, "text/plain", "Error: SSID vacio");
    } });

        server->begin();

        // Bucle infinito del modo configuración
        while (true)
        {
            server->handleClient();

            delay(1);
        }
    }
};

#endif