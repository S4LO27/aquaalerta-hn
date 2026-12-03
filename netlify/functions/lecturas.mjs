// AquaAlerta HN · Servidor de lecturas de los sensores ultrasónicos
//
//   POST /api/lecturas   → el sensor (ESP32) envía una medición
//        Encabezado: x-aqua-key: <la clave guardada en Netlify como AQUA_DEVICE_KEY>
//        Cuerpo JSON: { "codigo": "TQ-001", "distancia_cm": 42.5, "nivel": 78.3, "bateria": 95, "rssi": -61 }
//        (basta con "codigo" y "nivel" o "distancia_cm")
//
//   GET  /api/lecturas            → última lectura y lecturas recientes de todos los tanques
//   GET  /api/lecturas?codigo=TQ-001 → historial de un tanque
//
// Las lecturas se guardan en Netlify Blobs (incluido en Netlify, sin otra cuenta).

import { getStore } from '@netlify/blobs';

const MAX_LECTURAS = 288; // con una lectura cada 5 minutos, son 24 horas por tanque

const CORS = {
  'access-control-allow-origin': '*',
  'access-control-allow-methods': 'GET, POST, OPTIONS',
  'access-control-allow-headers': 'content-type, x-aqua-key'
};

function json(data, status = 200) {
  return new Response(JSON.stringify(data), {
    status,
    headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store', ...CORS }
  });
}

function num(v) {
  const n = typeof v === 'string' ? Number(v.replace(',', '.')) : v;
  return typeof n === 'number' && Number.isFinite(n) ? n : null;
}

export function normCode(v) {
  const m = String(v || '').trim().toUpperCase().replace(/\s/g, '').match(/^([A-Z]{2})-?(\d{1,6})$/);
  return m ? m[1] + '-' + String(Number(m[2])).padStart(3, '0') : null;
}

function deviceKey() {
  try { if (globalThis.Netlify && Netlify.env) return Netlify.env.get('AQUA_DEVICE_KEY'); } catch (e) {}
  return process.env.AQUA_DEVICE_KEY;
}

export default async (req) => {
  if (req.method === 'OPTIONS') return new Response(null, { status: 204, headers: CORS });
  const store = getStore('lecturas');

  if (req.method === 'POST') {
    const key = deviceKey();
    if (!key) return json({ ok: false, error: 'Falta configurar la variable AQUA_DEVICE_KEY en Netlify.' }, 503);
    if (req.headers.get('x-aqua-key') !== key) return json({ ok: false, error: 'Clave del sensor incorrecta.' }, 401);

    let body;
    try { body = await req.json(); } catch (e) { return json({ ok: false, error: 'El cuerpo no es un JSON válido.' }, 400); }

    const codigo = normCode(body.codigo || body.code);
    if (!codigo) return json({ ok: false, error: 'Falta el código del tanque, por ejemplo "TQ-001".' }, 400);

    const nivel = num(body.nivel);
    const distancia = num(body.distancia_cm);
    if (nivel === null && distancia === null) return json({ ok: false, error: 'Falta "nivel" o "distancia_cm".' }, 400);

    const lectura = {
      ts: Date.now(),
      nivel: nivel === null ? null : Math.round(Math.min(100, Math.max(0, nivel)) * 10) / 10,
      distancia_cm: distancia === null ? null : Math.round(distancia * 10) / 10,
      bateria: num(body.bateria),
      rssi: num(body.rssi)
    };

    const prev = (await store.get(codigo, { type: 'json' })) || { codigo, lecturas: [] };
    prev.lecturas = (prev.lecturas || []).concat([lectura]).slice(-MAX_LECTURAS);
    prev.ultima = lectura;
    await store.setJSON(codigo, prev);
    return json({ ok: true, codigo, lectura });
  }

  if (req.method === 'GET') {
    const url = new URL(req.url);
    const uno = url.searchParams.get('codigo');
    if (uno) {
      const codigo = normCode(uno);
      if (!codigo) return json({ ok: false, error: 'Código no válido.' }, 400);
      const d = await store.get(codigo, { type: 'json' });
      return json({ ok: true, ahora: Date.now(), codigo, ultima: d ? d.ultima : null, lecturas: d ? d.lecturas : [] });
    }
    const { blobs } = await store.list();
    const datos = await Promise.all(blobs.map((b) => store.get(b.key, { type: 'json' })));
    return json({
      ok: true,
      ahora: Date.now(),
      tanques: datos.filter(Boolean).map((d) => ({ codigo: d.codigo, ultima: d.ultima, lecturas: (d.lecturas || []).slice(-48) }))
    });
  }

  return json({ ok: false, error: 'Método no permitido.' }, 405);
};

export const config = { path: '/api/lecturas' };
