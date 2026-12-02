// Símbolo de Agro Control: pin de parcela georreferenciada con un brote y la franja de suelo.
// fondo="oscuro" es la versión para fondos azul marino (pin blanco).
const COLORES = {
  claro: { pin: '#0b4f8a', interior: '#ffffff', suelo: '#0b4f8a', verde: '#3b9a2d', verdeClaro: '#6cbf3f' },
  oscuro: { pin: '#ffffff', interior: '#002147', suelo: '#2f6fae', verde: '#8dc63f', verdeClaro: '#b5e06a' },
}

export function Logo({ fondo = 'claro', className }: { fondo?: 'claro' | 'oscuro'; className?: string }) {
  const c = COLORES[fondo]
  return (
    <svg viewBox="0 0 200 240" className={className} role="img" aria-label="Agro Control">
      <path d="M100 232 C 72 188, 22 150, 22 96 A 78 78 0 1 1 178 96 C 178 150, 128 188, 100 232 Z" fill={c.pin} />
      <circle cx="100" cy="96" r="54" fill={c.interior} />
      {/* franja verde y suelo: segmentos del círculo interior por debajo de y=114 y y=120 */}
      <path d="M49.09 114 H150.91 A54 54 0 0 1 49.09 114 Z" fill={c.verde} />
      <path d="M51.63 120 H148.37 A54 54 0 0 1 51.63 120 Z" fill={c.suelo} />
      <rect x="95.5" y="84" width="9" height="32" rx="4.5" fill={c.verde} />
      <path d="M100 92 C 97 68, 78 54, 56 58 C 58 80, 75 94, 100 92 Z" fill={c.verde} />
      <path d="M100 84 C 104 58, 125 44, 148 48 C 144 72, 125 88, 100 84 Z" fill={c.verdeClaro} />
    </svg>
  )
}
