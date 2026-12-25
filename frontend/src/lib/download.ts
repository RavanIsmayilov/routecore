import type { Feature, LineString } from 'geojson'
import type { Route } from '@/engine/types'
import { lineOf, type Network } from '@/lib/network'

export function routeToGeoJson(network: Network, route: Route): Feature<LineString> {
  return {
    type: 'Feature',
    properties: {
      distance_meters: route.distance_meters,
      estimated_seconds: route.estimated_seconds,
    },
    geometry: { type: 'LineString', coordinates: lineOf(network, route.nodes) },
  }
}

export function downloadJson(name: string, document: unknown) {
  const url = URL.createObjectURL(new Blob([JSON.stringify(document, null, 2)], { type: 'application/geo+json' }))
  const link = Object.assign(window.document.createElement('a'), { href: url, download: name })
  link.click()
  URL.revokeObjectURL(url)
}
