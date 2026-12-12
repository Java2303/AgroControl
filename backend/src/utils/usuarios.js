const ROLES = ['admin_ciat', 'agronomo', 'productor'];

// revisa el cambio que pide el admin sobre una cuenta
const validarCambioUsuario = (cuerpo, idAdministrador, idObjetivo) => {
    const { rol, activo } = cuerpo || {};
    if (rol === undefined && activo === undefined) {
        return { error: 'Indique el rol o el estado de la cuenta.' };
    }
    if (rol !== undefined && !ROLES.includes(rol)) {
        return { error: 'El rol no es válido.' };
    }
    if (activo !== undefined && typeof activo !== 'boolean') {
        return { error: 'El estado de la cuenta no es válido.' };
    }
    // el admin no se puede quitar el acceso a si mismo, si no nadie podria administrar
    if (idAdministrador === idObjetivo) {
        return { error: 'No puede cambiar el rol ni desactivar su propia cuenta.' };
    }
    const cambios = {};
    if (rol !== undefined) cambios.rol = rol;
    if (activo !== undefined) cambios.activo = activo;
    return { cambios };
};

module.exports = { ROLES, validarCambioUsuario };
