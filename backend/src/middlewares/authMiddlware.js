const jwt = require('jsonwebtoken');

const verificarToken = (req, res, next) => {
    const authHeader = req.header('Authorization') || '';
    const [esquema, token] = authHeader.split(' ');

    if (esquema !== 'Bearer' || !token) {
        return res.status(401).json({
            message: "Acceso denegado. No se proporcionó la credencial de acceso."
        });
    }

    try {
        // solo acepta tokens firmados por el servidor
        const verificado = jwt.verify(token, process.env.JWT_SECRET, { algorithms: ['HS256'] });

        if (!verificado || !verificado.id) {
            return res.status(401).json({ message: "Credencial inválida." });
        }

        req.usuario = { id: verificado.id, rol: verificado.rol };
        next();
    } catch (error) {
        return res.status(401).json({
            message: "Credencial inválida o expirada. Por favor, inicie sesión nuevamente."
        });
    }
};

// deja pasar solo a los roles que pueden entrar a esa ruta
const permitirRoles = (...roles) => (req, res, next) => {
    if (!req.usuario || !roles.includes(req.usuario.rol)) {
        return res.status(403).json({
            message: "No tiene permisos para realizar esta operación."
        });
    }
    next();
};

module.exports = verificarToken;
module.exports.permitirRoles = permitirRoles;
