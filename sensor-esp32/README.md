# Sensor de nivel AquaAlerta HN (ESP32 + ultrasónico)

## Materiales (por tanque)
- 1 placa **ESP32** (ESP32 DevKit / "ESP32 Dev Module")
- 1 sensor ultrasónico **JSN-SR04T** (a prueba de agua, recomendado) o **HC-SR04** (solo para pruebas)
- 2 resistencias (1 kΩ y 2 kΩ) para bajar a 3.3 V la señal ECHO
- Fuente de 5 V (cargador de celular con cable USB) y una caja para proteger la placa

## Conexiones
| Sensor | ESP32 |
|---|---|
| VCC | 5V (VIN) |
| GND | GND |
| TRIG | GPIO 5 |
| ECHO | GPIO 18 a través del divisor: ECHO → 1 kΩ → GPIO 18 → 2 kΩ → GND |

El sensor va en la tapa del tanque, apuntando hacia abajo, lejos de la entrada de agua.

## Pasos
1. En Netlify: **Project configuration → Environment variables → Add a variable**
   - Key: `AQUA_DEVICE_KEY`
   - Value: una clave larga que inventes (ejemplo: 20 letras y números)
   - Después: **Deploys → Trigger deploy → Deploy project** para que se aplique.
2. Instala **Arduino IDE** y la placa **esp32** (Espressif) desde el Gestor de tarjetas.
3. Abre `AquaAlerta_Sensor/AquaAlerta_Sensor.ino` y cambia la sección **CONFIGURACIÓN**:
   - nombre y clave del WiFi
   - `CLAVE_SENSOR`: la misma clave de Netlify
   - `CODIGO_TANQUE`: el código del tanque en la app (TQ-001, TQ-002…)
   - `DIST_LLENO_CM` y `DIST_VACIO_CM`: mide con cinta métrica desde el sensor hasta el agua con el tanque lleno, y hasta el fondo
4. Conecta el ESP32 por USB, elige la placa y el puerto, y súbelo.
5. Abre el **Monitor serie** (115200): debe decir `respuesta 200`. En la app, el tanque mostrará **En vivo**.

## Cómo lo usa la app
- Revisa las lecturas cada 30 segundos.
- **Posible fuga:** el nivel baja más del % configurado en una hora (Configuración → Umbrales → Descenso rápido).
- **Nivel bajo:** el nivel queda por debajo del mínimo configurado.
- **Sin señal:** el sensor no envía lecturas desde hace más de 30 minutos.

## Probar sin sensor
Desde una computadora (cambia la clave y la dirección):
```
curl -X POST https://aquaaletar-honduras.netlify.app/api/lecturas \
  -H "content-type: application/json" -H "x-aqua-key: TU_CLAVE" \
  -d '{"codigo":"TQ-001","nivel":64,"distancia_cm":95}'
```
