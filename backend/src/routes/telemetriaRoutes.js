const express = require('express');
const router = express.Router();
const telemetriaController = require('../controllers/telemetriaController');
const { limitarIntentos } = require('../middlewares/rateLimit');

// hay limite de 30 por minuto, pa no saturar la api de envio de telimetria
router.post('/telemetria', limitarIntentos({ ventanaMs: 60 * 1000, maximo: 30 }), telemetriaController.recibirTelemetria);
module.exports = router;