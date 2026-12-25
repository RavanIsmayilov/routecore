import type { Plan, Route } from '@/engine/types'
import { formatDistance, formatDuration } from '@/lib/format'

function Column({ label, route, strong }: { label: string; route: Route | null | undefined; strong?: boolean }) {
  return (
    <div>
      <dt className="text-ink-muted">{label}</dt>
      <dd className={`mt-0.5 text-2xl font-bold tracking-[-0.01em] ${strong ? 'text-brand-deep' : ''}`}>
        {route ? formatDuration(route.estimated_seconds) : 'No way through'}
      </dd>
      {route && <dd className="text-sm text-ink-muted">{formatDistance(route.distance_meters)}</dd>}
    </div>
  )
}

export function DetourSummary({ plan }: { plan: Plan }) {
  return (
    <dl className="grid grid-cols-2 gap-4">
      <Column label="All roads open" route={plan.before} />
      <Column label="With these closed" route={plan.routes[0]} strong />
    </dl>
  )
}
