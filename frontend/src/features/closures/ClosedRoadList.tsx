import type { Road } from '@/engine/types'
import { formatCount, formatDistance } from '@/lib/format'
import { type Network, roadsByName, sectionLabel } from '@/lib/network'
import { Button } from '@/ui/Button'

interface ClosedRoadListProps {
  network: Network
  roads: Road[]
  onReopen: (roads: Road[]) => void
}

const describe = (network: Network, sections: Road[]) => {
  const length = formatDistance(sections.reduce((sum, road) => sum + road.distance_meters, 0))
  const only = sections.length === 1 ? sections[0] : undefined
  return only ? `${sectionLabel(network, only)}, ${length}` : `${formatCount(sections.length, 'section')}, ${length}`
}

export function ClosedRoadList({ network, roads, onReopen }: ClosedRoadListProps) {
  return (
    <ul className="border-b border-line">
      {[...roadsByName(roads)].map(([name, sections]) => (
        <li key={name} className="flex items-center gap-4 border-t border-line py-3">
          <div className="min-w-0 flex-1">
            <p className="text-[17px] font-semibold">{name}</p>
            <p className="text-sm text-ink-muted">{describe(network, sections)}</p>
          </div>
          <Button size="sm" onClick={() => onReopen(sections)}>
            Reopen
          </Button>
        </li>
      ))}
    </ul>
  )
}
