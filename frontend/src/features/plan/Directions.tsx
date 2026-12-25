import type { Route } from '@/engine/types'
import { formatDistance, formatDuration } from '@/lib/format'
import { toSteps } from '@/lib/route'

export function Directions({ route }: { route: Route }) {
  return (
    <ol className="grid max-h-39 auto-rows-min gap-x-10 overflow-y-auto sm:grid-cols-2 xl:grid-cols-3">
      {toSteps(route.segments).map((step, index) => (
        <li key={index} className="flex items-baseline gap-3 border-b border-line py-2">
          <span className="w-5 shrink-0 text-ink-muted">{index + 1}</span>
          <span className="min-w-0 flex-1 truncate font-semibold">{step.name}</span>
          <span className="text-sm text-ink-muted">
            {formatDistance(step.distance)}, {formatDuration(step.seconds)}
          </span>
        </li>
      ))}
    </ol>
  )
}
