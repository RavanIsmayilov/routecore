import { NavLink, useLocation } from 'react-router'
import { isDemo } from '@/engine'

const pages = [
  { path: '/', label: 'Plan' },
  { path: '/closed-roads', label: 'Closed roads' },
  { path: '/algorithms', label: 'Compare algorithms' },
  { path: '/network', label: 'Network' },
]

export function Header() {
  const { search } = useLocation()
  return (
    <header className="flex h-16 shrink-0 items-stretch gap-8 border-b border-line px-6 max-md:h-auto max-md:flex-col max-md:gap-0 max-md:px-4">
      <p className="flex items-center text-2xl font-extrabold tracking-[-0.03em] text-brand max-md:pt-3">routecore</p>
      <nav aria-label="Pages" className="flex items-stretch gap-7 overflow-x-auto max-md:gap-5 max-md:[scrollbar-width:none]">
        {pages.map((page) => (
          <NavLink
            key={page.path}
            to={{ pathname: page.path, search }}
            end
            className="flex items-center border-y-3 border-transparent font-medium whitespace-nowrap text-ink-soft transition-colors duration-150 -outline-offset-2 hover:text-ink aria-[current=page]:border-b-brand aria-[current=page]:font-bold aria-[current=page]:text-ink max-md:h-11"
          >
            {page.label}
          </NavLink>
        ))}
      </nav>
      {isDemo && (
        <p className="ml-auto flex items-center text-sm text-ink-muted max-lg:hidden">
          Invented city. The C++ engine runs in your browser.
        </p>
      )}
    </header>
  )
}
