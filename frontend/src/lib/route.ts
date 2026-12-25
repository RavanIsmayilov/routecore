import type { Route, Segment } from '@/engine/types'

export interface Step {
  name: string
  distance: number
  seconds: number
  toll: boolean
}

export interface SpeedSection {
  name: string
  start: number
  end: number
  speed: number
}

export function toSteps(segments: Segment[]): Step[] {
  return segments.reduce<Step[]>((steps, segment) => {
    const previous = steps.at(-1)
    if (previous?.name === segment.name) {
      previous.distance += segment.distance_meters
      previous.seconds += segment.seconds
      return steps
    }
    steps.push({
      name: segment.name,
      distance: segment.distance_meters,
      seconds: segment.seconds,
      toll: segment.toll,
    })
    return steps
  }, [])
}

export function toSpeedSections(segments: Segment[]): SpeedSection[] {
  let covered = 0
  return segments.map((segment) => {
    const start = covered
    covered += segment.distance_meters
    const speed = segment.seconds > 0 ? (segment.distance_meters / segment.seconds) * 3.6 : 0
    return { name: segment.name, start, end: covered, speed }
  })
}

export function mainStreet(route: Route): string {
  const totals = new Map<string, number>()
  for (const { name, distance_meters } of route.segments) totals.set(name, (totals.get(name) ?? 0) + distance_meters)
  return [...totals].reduce((longest, item) => (item[1] > longest[1] ? item : longest), ['', 0])[0]
}

export const usesToll = (route: Route) => route.segments.some((segment) => segment.toll)

export const samePath = (left: Route, right: Route) => left.edges.join() === right.edges.join()
