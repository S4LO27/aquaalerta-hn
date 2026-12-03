/*
  AquaAlerta HN · Sensor de nivel ultrasónico por WiFi
  ----------------------------------------------------
  Placa:   ESP32 (cualquier "ESP32 Dev Module")
  Sensor:  JSN-SR04T (a prueba de agua, recomendado para tanques) o HC-SR04
  Qué hace: mide la distancia del sensor al agua, calcula el nivel del tanque en %
            y lo envía cada cierto tiempo a la app AquaAlerta por WiFi.

  Conexiones (JSN-SR04T o HC-SR04):
    VCC  -> 5V (VIN) del ESP32
    GND  -> GND
    TRIG -> GPIO 5
    ECHO -> GPIO 18  (¡usa un divisor de voltaje! ECHO sale a 5 V y el ESP32 acepta 3.3 V:
                      ECHO -> resistencia 1 kΩ -> GPIO 18 -> resistencia 2 kΩ -> GND)

  Instalación del sensor:
    Montarlo en la tapa del tanque, apuntando hacia abajo, centrado y lejos de la entrada de agua.

  Antes de subir el programa, cambia SOLO la sección "CONFIGURACIÓN".
  En Arduino IDE: instala la placa "esp32" (Espressif) desde el Gestor de tarjetas.
  No necesita librerías extra.
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// ======================= CONFIGURACIÓN =======================
const char* WIFI_NOMBRE   = "NOMBRE_DE_TU_WIFI";
const char* WIFI_CLAVE    = "CLAVE_DE_TU_WIFI";

// Dirección de la app (la misma del enlace) + /api/lecturas
const char* SERVIDOR      = "https://aquaaletar-honduras.netlify.app/api/lecturas";
// La misma clave que guardaste en Netlify como AQUA_DEVICE_KEY
const char* CLAVE_SENSOR  = "PEGA_AQUI_LA_CLAVE";

// Código del tanque que aparece en la app y en su etiqueta QR
const char* CODIGO_TANQUE = "TQ-001";

// Medidas del tanque, en centímetros (mídelas con cinta métrica)
const float DIST_LLENO_CM = 25.0;   // distancia del sensor al agua cuando el tanque está LLENO
const float DIST_VACIO_CM = 220.0;  // distancia del sensor al fondo (tanque VACÍO)

// Cada cuánto enviar una lectura
const unsigned long INTERVALO_MS = 5UL * 60UL * 1000UL;  // 5 minutos

// Pines
const int PIN_TRIG = 5;
const int PIN_ECHO = 18;
// =============================================================

float medirDistanciaCm() {
  // Toma 7 mediciones y usa la del medio (mediana) para quitar lecturas raras
  float v[7];
  int n = 0;
  for (int i = 0; i < 7; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(4);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(20);  // el JSN-SR04T necesita un pulso más largo
    digitalWrite(PIN_TRIG, LOW);
    unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000UL);  // máximo ~5 m
    if (us > 0) v[n++] = us * 0.0343f / 2.0f;
    delay(70);
  }
  if (n == 0) return -1;  // sin eco: revisar cables o sensor
  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (v[j] < v[i]) { float t = v[i]; v[i] = v[j]; v[j] = t; }
  return v[n / 2];
}

float calcularNivel(float distanciaCm) {
  float rango = DIST_VACIO_CM - DIST_LLENO_CM;
  if (rango <= 0) return 0;
  float nivel = (DIST_VACIO_CM - distanciaCm) / rango * 100.0f;
  if (nivel < 0) nivel = 0;
  if (nivel > 100) nivel = 100;
  return nivel;
}

void conectarWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Conectando a %s", WIFI_NOMBRE);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NOMBRE, WIFI_CLAVE);
  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? " conectado" : " sin conexión");
}

void enviarLectura(float distanciaCm, float nivel) {
  conectarWifi();
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure cliente;
  cliente.setInsecure();  // simplifica el certificado HTTPS (suficiente para este proyecto)

  HTTPClient http;
  if (!http.begin(cliente, SERVIDOR)) { Serial.println("No se pudo abrir la conexión"); return; }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-aqua-key", CLAVE_SENSOR);

  char cuerpo[160];
  snprintf(cuerpo, sizeof(cuerpo),
           "{\"codigo\":\"%s\",\"distancia_cm\":%.1f,\"nivel\":%.1f,\"rssi\":%d}",
           CODIGO_TANQUE, distanciaCm, nivel, WiFi.RSSI());

  int codigo = http.POST((uint8_t*)cuerpo, strlen(cuerpo));
  Serial.printf("Enviado %s -> respuesta %d\n", cuerpo, codigo);
  if (codigo != 200) Serial.println(http.getString());  // muestra el motivo si algo falla
  http.end();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
  delay(500);
  Serial.println("AquaAlerta HN - sensor de nivel");
  conectarWifi();
}

unsigned long ultimoEnvio = 0;
bool primero = true;

void loop() {
  if (primero || millis() - ultimoEnvio >= INTERVALO_MS) {
    primero = false;
    ultimoEnvio = millis();
    float d = medirDistanciaCm();
    if (d < 0) {
      Serial.println("Sin lectura del sensor: revisa las conexiones");
    } else {
      float nivel = calcularNivel(d);
      Serial.printf("Distancia: %.1f cm  ->  Nivel: %.1f %%\n", d, nivel);
      enviarLectura(d, nivel);
    }
  }
  delay(200);
}
