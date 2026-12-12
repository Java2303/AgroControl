// limita cuantas veces una misma IP puede pedir algo, asi frena a los que prueban contraseñas
const limitarIntentos = ({ ventanaMs = 15 * 60 * 1000, maximo = 10 } = {}) => {
    const intentos = new Map();

    // cada tanto borra las IPs viejas
    const limpieza = setInterval(() => {
        const ahora = Date.now();
        for (const [ip, registro] of intentos) {
            if (registro.reinicio <= ahora) intentos.delete(ip);
        }
    }, ventanaMs);
    limpieza.unref();

    return (req, res, next) => {
        // en Render todo pasa por Cloudflare, por eso la IP real del cliente viene en CF-Connecting-IP
        const ip = req.get('cf-connecting-ip') || req.ip || req.socket.remoteAddress;
        const ahora = Date.now();
        let registro = intentos.get(ip);

        if (!registro || registro.reinicio <= ahora) {
            registro = { total: 0, reinicio: ahora + ventanaMs };
            intentos.set(ip, registro);
        }

        registro.total += 1;

        if (registro.total > maximo) {
            res.set('Retry-After', String(Math.ceil((registro.reinicio - ahora) / 1000)));
            return res.status(429).json({
                message: "Demasiados intentos. Intente nuevamente mas tarde."
            });
        }
        next();
    };
};

module.exports = { limitarIntentos };
