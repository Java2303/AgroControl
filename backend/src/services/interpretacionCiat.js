// rangos del pH
const CLASES_PH = [
    { hasta: 4.5, clase: 'Muy fuertemente ácido', abierto: true },
    { hasta: 5.2, clase: 'Fuertemente ácido' },
    { hasta: 5.9, clase: 'Moderadamente ácido' },
    { hasta: 6.5, clase: 'Suavemente ácido' },
    { hasta: 7.0, clase: 'Neutro' },
    { hasta: 7.5, clase: 'Suavemente alcalino' },
    { hasta: 8.0, clase: 'Moderadamente alcalino' },
];

// transforma el potasio (1 cmolc/kg de K = 391 mg/kg)
const MG_POR_CMOLC_K = 391;

const clasificarPh = (ph) => {
    const v = Math.round(Number(ph) * 10) / 10;
    for (const c of CLASES_PH) {
        if (c.abierto ? v < c.hasta : v <= c.hasta) return c.clase;
    }
    return 'Fuertemente alcalino';
};

// rangos del fosforo
const clasificarFosforo = (p) => (Number(p) < 6 ? 'Bajo' : Number(p) <= 15 ? 'Medio' : 'Alto');

// rangos del potasio
const clasificarPotasio = (kMgKg) => {
    const cmolc = Number(kMgKg) / MG_POR_CMOLC_K;
    return cmolc < 0.21 ? 'Bajo' : cmolc <= 0.65 ? 'Medio' : 'Alto';
};

const UMBRALES = {
    humedad: { optimo: [40, 70], alerta: [30, 80] },
    temperatura: { optimo: [18, 28], alerta: [12, 35] },
    ph: { optimo: [6.0, 7.5], alerta: [5.5, 8.0] },
    nitrogeno: { optimo: [80, 150], alerta: [50, 180] },
};

const estadoOperativo = (variable, valor) => {
    const u = UMBRALES[variable];
    if (valor < u.alerta[0] || valor > u.alerta[1]) return 'critico';
    if (valor < u.optimo[0] || valor > u.optimo[1]) return 'alerta';
    return 'optimo';
};

// toma la lectura y devuelve la categoria, el diagnostico y las recomendaciones
const diagnosticarLectura = (lectura) => {
    const l = Object.fromEntries(Object.entries(lectura).map(([k, v]) => [k, Number(v)]));
    const estados = Object.fromEntries(Object.keys(UMBRALES).map((k) => [k, estadoOperativo(k, l[k])]));
    const interpretacion = {
        ph: clasificarPh(l.ph),
        fosforo: clasificarFosforo(l.fosforo),
        potasio: clasificarPotasio(l.potasio),
    };

    const hallazgos = [];
    const recomendaciones = [];
    if (l.ph < 6.0) {
        hallazgos.push(`suelo ${interpretacion.ph.toLowerCase()} (pH ${l.ph.toFixed(1)})`);
        recomendaciones.push({ regla: 'R-01', texto: 'Encalado agrícola (carbonato de calcio) para elevar el pH y mejorar la disponibilidad de fósforo.' });
    }
    if (l.nitrogeno < 80) {
        hallazgos.push(`nitrógeno bajo (${l.nitrogeno.toFixed(0)} mg/kg)`);
        recomendaciones.push({ regla: 'R-02', texto: 'Fertilización nitrogenada moderada (urea o sulfato de amonio) antes de la siguiente fase activa.' });
    }
    if (l.humedad < 40) {
        hallazgos.push(`humedad baja (${l.humedad.toFixed(1)} %)`);
        recomendaciones.push({ regla: 'R-03', texto: 'Riego suplementario prioritario o cobertura con rastrojo.' });
    }
    const bajos = [interpretacion.fosforo === 'Bajo' && 'fósforo', interpretacion.potasio === 'Bajo' && 'potasio'].filter(Boolean);
    if (bajos.length) {
        hallazgos.push(`${bajos.join(' y ')} en nivel bajo según la tabla del CIAT`);
        recomendaciones.push({ regla: 'R-04', texto: `Fertilización ${bajos.map((b) => (b === 'fósforo' ? 'fosfatada' : 'potásica')).join(' y ')} y análisis de laboratorio confirmatorio.` });
    }
    if (recomendaciones.length === 0) {
        recomendaciones.push({ regla: 'R-05', texto: 'Mantener el manejo actual; monitoreo estable.' });
    }

    const valores = Object.values(estados);
    const calificacion = valores.includes('critico') ? 'Crítico'
        : valores.includes('alerta') || bajos.length ? 'Requiere atención' : 'Óptimo';
    const diagnostico = hallazgos.length
        ? `Se identifica ${hallazgos.join('; ')}.`
        : 'Las variables medidas se encuentran dentro de los rangos óptimos y los niveles de fósforo y potasio no son limitantes.';

    return { estados, interpretacion, calificacion, diagnostico, recomendaciones };
};

module.exports = { clasificarPh, clasificarFosforo, clasificarPotasio, estadoOperativo, diagnosticarLectura, MG_POR_CMOLC_K };
