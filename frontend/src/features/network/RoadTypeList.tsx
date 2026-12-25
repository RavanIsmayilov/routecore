import { formatCount, formatDistance, formatRoadType, travellerNames } from '@/lib/format'
import { palette } from '@/map/palette'
import { Meter } from '@/ui/Meter'
import type { RoadTypeSummary } from './road-types'

interface RoadTypeListProps {
  types: RoadTypeSummary[]
  selected: string | null
  onSelect: (type: string | null) => void
}

export function RoadTypeList({ types, selected, onSelect }: RoadTypeListProps) {
  const longest = Math.max(...types.map((type) => type.distance))
  return (
    <ul className="-mx-3 border-b border-line">
      {types.map((item) => (
        <li key={item.type} className="border-t border-line">
          <button
            type="button"
            aria-pressed={selected === item.type}
            onClick={() => onSelect(selected === item.type ? null : item.type)}
            className="grid w-full gap-2 px-3 py-4 text-left transition-colors duration-150 hover:bg-paper aria-pressed:bg-paper"
          >
            <span className="flex items-baseline justify-between gap-4 text-[17px] font-semibold">
              {formatRoadType(item.type)}
              <span>{formatDistance(item.distance)}</span>
            </span>
            <Meter share={item.distance / longest} color={selected === item.type ? palette.brand : '#8b8983'} />
            <span className="text-sm text-ink-muted">
              {formatCount(item.sections, 'section')}, open to {item.modes.map((mode) => travellerNames[mode]).join(', ')}
            </span>
          </button>
        </li>
      ))}
    </ul>
  )
}
