import type { PlannedRoute } from '@/engine/types'
import { formatDistance, formatDuration, formatKinds } from '@/lib/format'
import { mainStreet, usesToll } from '@/lib/route'
import { routeColors } from '@/map/palette'

interface RouteOptionsProps {
  routes: PlannedRoute[]
  selected: number
  onSelect: (index: number) => void
}

export function RouteOptions({ routes, selected, onSelect }: RouteOptionsProps) {
  return (
    <ul className="-mx-3 border-b border-line">
      {routes.map((route, index) => (
        <li key={route.kinds.join()} className="border-t border-line">
          <button
            type="button"
            aria-pressed={index === selected}
            onClick={() => onSelect(index)}
            className="flex w-full items-center gap-3.5 px-3 py-3.5 text-left transition-colors duration-150 hover:bg-paper aria-pressed:bg-paper"
          >
            <span className="h-10 w-1.5 shrink-0 rounded-full" style={{ backgroundColor: routeColors[route.kinds[0]] }} />
            <span className="min-w-0 flex-1">
              <span className="block text-[17px] font-semibold">{formatKinds(route.kinds)}</span>
              <span className="block truncate text-sm text-ink-muted">
                Via {mainStreet(route)}
                {usesToll(route) && ', toll'}
              </span>
            </span>
            <span className="shrink-0 text-right">
              <span className={`block text-[17px] font-semibold ${index === selected ? 'text-brand-deep' : ''}`}>
                {formatDuration(route.estimated_seconds)}
              </span>
              <span className="block text-sm text-ink-muted">{formatDistance(route.distance_meters)}</span>
            </span>
          </button>
        </li>
      ))}
    </ul>
  )
}
