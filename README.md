# AquaAlerta HN

App web (instalable en el celular) para monitorear tanques de agua en San Pedro Sula: estado y nivel de cada tanque, alertas de fugas y mantenimiento, órdenes de trabajo con fotos, mapa con ubicación GPS, escáner de códigos QR de los tanques y reportes.

## Archivos

| Archivo | Para qué sirve |
|---|---|
| `index.html` | La app completa |
| `manifest.webmanifest` | Permite instalarla como app en el celular |
| `sw.js` | Hace que funcione sin internet y se actualice sola |
| `icon-*.png`, `apple-touch-icon.png` | Íconos de la app |
| `netlify.toml` | Configuración de publicación en Netlify |
| `netlify/functions/lecturas.mjs` | Servidor que recibe las lecturas de los sensores (`/api/lecturas`) |
| `package.json` | Librería que usa el servidor para guardar las lecturas |
| `sensor-esp32/` | Programa para el sensor ultrasónico (ESP32) y guía de instalación |

## Publicación

Netlify está conectado a este repositorio: cada cambio que se sube aquí se publica solo en el enlace de la app, en uno o dos minutos.

## Sensores ultrasónicos por WiFi

1. En Netlify, crear la variable de entorno `AQUA_DEVICE_KEY` (una clave secreta) y volver a publicar.
2. Programar cada sensor con `sensor-esp32/AquaAlerta_Sensor/AquaAlerta_Sensor.ino` (ver `sensor-esp32/README.md`).
3. Cada sensor envía su lectura a `/api/lecturas`; la app la consulta cada 30 segundos y genera alertas de posible fuga (descenso rápido) y de nivel bajo.
