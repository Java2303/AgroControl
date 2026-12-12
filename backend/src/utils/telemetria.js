// lo que envía el ESP32 a POST /api/telemetria
const crypto = require('crypto');

// son los rangos que puede llegar el sensor (RN-15)
const RANGOS = {
    humedad: { min: 0, max: 100, columna: 'humedad_suelo', nombre: 'La humedad' },
    temperatura: { min: -40, max: 80, columna: 'temperatura_suelo', nombre: 'La temperatura' },
    conductividad: { min: 0, max: 20000, columna: 'conductividad_electrica', nombre: 'La conductividad eléctrica' },
    ph: { min: 0, max: 14, columna: 'ph', nombre: 'El pH' },
    nitrogeno: { min: 0, max: 1999, columna: 'nitrogeno', nombre: 'El nitrógeno' },
    fosforo: { min: 0, max: 1999, columna: 'fosforo', nombre: 'El fósforo' },
    potasio: { min: 0, max: 1999, columna: 'potasio', nombre: 'El potasio' },
};

// cuanto se acepta que la hora del nodo este adelantada o atrasada
const ADELANTO_MAX_MS = 5 * 60 * 1000;
const ANTIGUEDAD_MAX_MS = 24 * 60 * 60 * 1000;

//Pone la MAC siempre en el mismo formato
const normalizarMac = (valor) => {
    if (typeof valor !== 'string') return null;
    const mac = valor.trim().toUpperCase().replace(/-/g, ':');
    return /^([0-9A-F]{2}:){5}[0-9A-F]{2}$/.test(mac) ? mac : null;
};

const generarToken = () => crypto.randomBytes(24).toString('base64url');
const hashToken = (token) => crypto.createHash('sha256').update(String(token)).digest('hex');
const tokenValido = (token, hashGuardado) => {
    if (typeof token !== 'string' || !token || typeof hashGuardado !== 'string' || hashGuardado.length !== 64) return false;
    return crypto.timingSafeEqual(Buffer.from(hashToken(token), 'hex'), Buffer.from(hashGuardado, 'hex'));
};

//ve si hay errores en ca paso de envio de la telemetria
const validarTelemetria = (body, ahora = Date.now()) => {
    const errores = [];
    const b = body && typeof body === 'object' ? body : {};
    const mac = normalizarMac(b.mac);
    if (!mac) errores.push('La dirección MAC del dispositivo es obligatoria y debe tener el formato AA:BB:CC:DD:EE:FF.');

    const valores = {};
    for (const [campo, r] of Object.entries(RANGOS)) {
        const v = typeof b[campo] === 'string' && b[campo].trim() !== '' ? Number(b[campo]) : b[campo];
        if (typeof v !== 'number' || !Number.isFinite(v)) {
            errores.push(`${r.nombre} es obligatorio y debe ser numérico.`);
        } else if (v < r.min || v > r.max) {
            errores.push(`${r.nombre} (${v}) está fuera del rango físico del sensor (${r.min} a ${r.max}).`);
        } else {
            valores[r.columna] = r.columna === 'conductividad_electrica' ? Math.round(v) : Math.round(v * 100) / 100;
        }
    }

    let fecha = new Date(ahora);
    const fechaNodo = b.fecha ?? b.timestamp;
    if (fechaNodo !== undefined && fechaNodo !== null && fechaNodo !== '') {
        const t = Date.parse(fechaNodo);
        if (Number.isFinite(t) && t <= ahora + ADELANTO_MAX_MS && t >= ahora - ANTIGUEDAD_MAX_MS) fecha = new Date(t);
    }
    const emulada = b.emulado === true;
    return { errores, datos: errores.length ? null : { mac, fecha, valores, emulada } };
};
module.exports = { RANGOS, normalizarMac, generarToken, hashToken, tokenValido, validarTelemetria };