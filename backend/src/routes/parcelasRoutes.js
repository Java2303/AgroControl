const express = require('express');
const router = express.Router();
const parcelasController = require('../controllers/parcelasController');
const telemetriaController = require('../controllers/telemetriaController');
const authMiddlware = require('../middlewares/authMiddlware');
const { permitirRoles } = require('../middlewares/authMiddlware');

// el productor solo puede ver parcelas
const gestionParcelas = permitirRoles('admin_ciat', 'agronomo');

router.post('/', authMiddlware, gestionParcelas, parcelasController.crearParcela);
router.get('/', authMiddlware, parcelasController.obtenerParcelas);
router.put('/:id', authMiddlware, gestionParcelas, parcelasController.actualizarParcela);
// las parcelas no se borran, se dan de baja y guardan su historial
router.patch('/:id/baja', authMiddlware, gestionParcelas, parcelasController.darDeBajaParcela);
// vincular o desvincular el ESP32, la clave se muestra una sola vez
router.post('/:id/dispositivo', authMiddlware, gestionParcelas, telemetriaController.vincularDispositivo);
router.delete('/:id/dispositivo', authMiddlware, gestionParcelas, telemetriaController.desvincularDispositivo);

module.exports = router;
