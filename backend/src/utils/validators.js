// revisa que la parcela no pase el limite de hectareas
function validarLimiteHectareas(hectareas) {
  const LIMITE_MAXIMO = 50;
  
  if (typeof hectareas !== 'number' || hectareas <= 0) {
    return false;
  }
  
  return hectareas <= LIMITE_MAXIMO;
}

module.exports = { validarLimiteHectareas };