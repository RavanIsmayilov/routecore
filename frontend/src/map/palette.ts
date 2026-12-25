import type { RouteKind } from '@/engine/types'

export const palette = {
  land: '#f4f1ea',
  water: '#c9dde6',
  park: '#d5e3c3',
  street: '#ffffff',
  streetCase: '#e0dacd',
  arterial: '#ffffff',
  arterialCase: '#d2cab8',
  tollway: '#fbe3a6',
  tollwayCase: '#d9b354',
  greenway: '#7e9a62',
  ink: '#21211f',
  brand: '#fc5200',
  tollFree: '#0060d0',
  short: '#7a5a3a',
} as const

export const routeColors: Record<RouteKind, string> = {
  fastest: palette.brand,
  no_tolls: palette.tollFree,
  shortest: palette.short,
}
