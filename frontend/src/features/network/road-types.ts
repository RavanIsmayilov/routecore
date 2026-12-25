import type { Mode, Road } from '@/engine/types'

export interface RoadTypeSummary {
  type: string
  sections: number
  distance: number
  modes: Mode[]
}

export function summarizeRoadTypes(roads: Road[]): RoadTypeSummary[] {
  return [...Map.groupBy(roads, (road) => road.road_type as string)]
    .map(([type, group]) => ({
      type,
      sections: group.length,
      distance: group.reduce((sum, road) => sum + road.distance_meters, 0),
      modes: [...new Set(group.flatMap((road) => road.modes))],
    }))
    .sort((left, right) => right.distance - left.distance)
}
