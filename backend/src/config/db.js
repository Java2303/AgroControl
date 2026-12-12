const { Pool } = require('pg');
const path = require('path');
require('dotenv').config({ path: path.resolve(__dirname, '../../.env') });

// en la nube (Neon) usa DATABASE_URL y siempre verifica el certificado del servidor
// en local usa las variables DB_ del .env
const databaseUrl = process.env.DATABASE_URL?.replace(/sslmode=(prefer|require|verify-ca)/, 'sslmode=verify-full');

const pool = databaseUrl
    ? new Pool({ connectionString: databaseUrl, max: 5 })
    : new Pool({
        user: process.env.DB_USER,
        host: process.env.DB_HOST,
        database: process.env.DB_NAME,
        password: String(process.env.DB_PASSWORD || ''),
        port: process.env.DB_PORT,
    });

if (!process.env.DATABASE_URL && !process.env.DB_PASSWORD) {
    console.error('ALERTA: no se definió DATABASE_URL ni DB_PASSWORD en el .env');
}

// si se corta la conexion (Neon dormido) que no se caiga el servidor
pool.on('error', (err) => {
    console.error('Error en una conexión inactiva de PostgreSQL:', err.message);
});

module.exports = {
    query: (text, params) => pool.query(text, params),
    pool,
};
