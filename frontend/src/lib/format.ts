import type { Mode, RouteKind } from '@/engine/types'

export function formatDuration(seconds: number): string {
  const total = Math.round(seconds)
  if (total < 60) return `${total} s`
  const hours = Math.floor(total / 3600)
  const minutes = Math.floor((total % 3600) / 60)
  if (hours > 0) return `${hours} h ${String(minutes).padStart(2, '0')} min`
  return `${minutes} min ${String(total % 60).padStart(2, '0')} s`
}

export function formatDistance(meters: number): string {
  return meters < 1000 ? `${Math.round(meters / 10) * 10} m` : `${(meters / 1000).toFixed(1)} km`
}

export const formatCount = (count: number, singular: string, plural = `${singular}s`) =>
  `${count} ${count === 1 ? singular : plural}`

const kindNames: Record<RouteKind, string> = {
  fastest: 'Fastest',
  no_tolls: 'No tolls',
  shortest: 'Shortest',
}

export function formatKinds(kinds: RouteKind[]): string {
  const [first, ...rest] = kinds.map((kind) => kindNames[kind])
  const others = rest.map((name) => name.toLowerCase())
  const last = others.pop()
  if (!last) return first ?? ''
  return `${[first, ...others].join(', ')} and ${last}`
}

export const modeNames: Record<Mode, string> = { car: 'Car', bicycle: 'Bicycle', walk: 'Walk' }

export const travellerNames: Record<Mode, string> = { car: 'cars', bicycle: 'bicycles', walk: 'walkers' }

export const roadTypeNames: Record<string, string> = {
  arterial: 'Main roads',
  street: 'Streets',
  tollway: 'Toll road',
  greenway: 'Paths',
}

export const formatRoadType = (type: string) => roadTypeNames[type] ?? type
