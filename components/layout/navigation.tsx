'use client'

import { useApp } from '@/lib/app-context'
import { ROL_LABEL, type ViewType } from '@/lib/types'
import { cn } from '@/lib/utils'
import { Logo } from '@/components/logo'

interface NavItem {
  id: ViewType
  label: string
  icon: string
  /** Etiqueta corta para la barra inferior del celular */
  shortLabel?: string
  /** Solo el administrador del CIAT gestiona cuentas (UC-04) */
  soloAdmin?: boolean
}

const navItems: NavItem[] = [
  { id: 'dashboard', label: 'Tablero', icon: 'home', shortLabel: 'Inicio' },
  { id: 'map', label: 'Mapa', icon: 'map' },
  { id: 'parcels', label: 'Parcelas', icon: 'landscape' },
  { id: 'sensors', label: 'Sensores', icon: 'sensors' },
  { id: 'history', label: 'Historial', icon: 'history' },
  { id: 'users', label: 'Usuarios', icon: 'manage_accounts', soloAdmin: true },
  { id: 'settings', label: 'Ajustes', icon: 'settings' },
]

export function Navigation() {
  const { state, navigate, logout } = useApp()
  const items = navItems.filter((item) => !item.soloAdmin || state.user?.userType === 'admin_ciat')

  return (
    <>
      <aside className="surface-dark hidden md:flex flex-col w-64 bg-[var(--primary)] text-[var(--on-primary)] h-screen fixed left-0 top-0 z-40">
        <div className="p-6 bg-[var(--primary-container)]/20">
          <div className="flex items-center gap-3">
            <Logo fondo="oscuro" className="w-9 h-11 flex-none" />
            <div>
              <h1 className="font-bold text-lg tracking-tight">AGRO CONTROL</h1>
              <p className="text-[var(--tertiary)]/70 text-xs font-medium">Gestión Inteligente</p>
            </div>
          </div>
        </div>

        <div className="p-4 bg-[var(--primary-container)]/10">
          <div className="flex items-center gap-3">
            <div className="w-10 h-10 rounded-xl bg-[var(--tertiary)]/12 flex items-center justify-center">
              <span className="material-symbols-outlined text-[var(--tertiary)]">person</span>
            </div>
            <div className="flex-1 min-w-0">
              <p className="font-semibold text-sm truncate">{state.user?.name || 'Usuario'}</p>
              <p className="text-[var(--tertiary)]/70 text-xs font-medium">{ROL_LABEL[state.user?.userType ?? 'agronomo'] ?? 'Ingeniero Agrónomo'}</p>
            </div>
          </div>
        </div>

        <nav className="flex-1 p-4">
          <div className="space-y-1.5">
            {items.map((item) => (
              <button
                key={item.id}
                onClick={() => navigate(item.id)}
                className={cn(
                  'w-full flex items-center gap-3 px-4 py-3 rounded-xl transition-smooth font-medium outline-none focus-visible:ring-2 focus-visible:ring-[#8dc63f]/60',
                  state.currentView === item.id
                    ? 'bg-[var(--tertiary)] text-[var(--on-tertiary-fixed)] shadow-ambient'
                    : 'text-[var(--on-primary)]/70 hover:bg-[var(--tertiary)]/10 hover:text-[var(--on-primary)]'
                )}
              >
                <span className="material-symbols-outlined text-xl">{item.icon}</span>
                <span>{item.label}</span>
              </button>
            ))}
          </div>
        </nav>

        <div className="p-4">
          <button
            onClick={logout}
            className="w-full flex items-center gap-3 px-4 py-3 rounded-xl text-[var(--on-primary)]/60 hover:bg-[var(--error)]/10 hover:text-[var(--error)] transition-smooth font-medium"
          >
            <span className="material-symbols-outlined text-xl">logout</span>
            <span>Cerrar Sesión</span>
          </button>
        </div>
      </aside>

      {/* Barra flotante sólida: la pestaña activa se expande, se pinta de verde y muestra su nombre */}
      <nav
        aria-label="Navegación principal"
        className="md:hidden fixed left-3 right-3 bottom-[calc(10px+env(safe-area-inset-bottom))] z-40 rounded-[28px] bg-[#002147] p-1.5 shadow-[0_12px_32px_rgba(0,16,38,0.45),0_2px_6px_rgba(0,16,38,0.3)] ring-1 ring-white/[0.06]"
      >
        <div className="flex items-center gap-1">
          {items.map((item) => {
            const activo = state.currentView === item.id
            const nombre = item.shortLabel ?? item.label
            return (
              <button
                key={item.id}
                onClick={() => navigate(item.id)}
                aria-label={nombre}
                aria-current={activo ? 'page' : undefined}
                className={cn(
                  'h-12 min-w-0 flex items-center justify-center gap-1.5 rounded-[22px] overflow-hidden outline-none focus-visible:ring-2 focus-visible:ring-[#8dc63f]/60',
                  'transition-all duration-500 ease-[cubic-bezier(0.32,0.72,0,1)] active:scale-[0.92]',
                  activo
                    ? 'grow-[2.4] px-3 bg-[#8dc63f] text-[#002147] shadow-[0_6px_14px_rgba(0,10,26,0.6)]'
                    : 'grow px-1 text-white/55 hover:text-white/80'
                )}
              >
                <span className={cn('icono-redondo flex-none', activo && 'activo')} aria-hidden="true">{item.icon}</span>
                <span
                  className={cn(
                    'text-[13px] font-semibold tracking-tight whitespace-nowrap transition-all duration-500',
                    activo ? 'opacity-100 max-w-[90px]' : 'opacity-0 max-w-0'
                  )}
                >
                  {nombre}
                </span>
              </button>
            )
          })}
        </div>
      </nav>
    </>
  )
}
