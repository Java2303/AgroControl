const express = require('express');
const router = express.Router();
const certificadosController = require('../controllers/certificadosController');
const authMiddlware = require('../middlewares/authMiddlware');
const { permitirRoles } = require('../middlewares/authMiddlware');
const { limitarIntentos } = require('../middlewares/rateLimit');

// el certificado lo emite el agronomo o el admin
router.post('/parcelas/:id/certificado', authMiddlware, permitirRoles('admin_ciat', 'agronomo'), certificadosController.emitirCertificado);
// cualquiera verifica con el codigo, el limite frena a los que intentan adivinar
router.get('/certificados/:codigo', limitarIntentos({ ventanaMs: 60 * 1000, maximo: 30 }), certificadosController.verificarCertificado);

module.exports = router;
