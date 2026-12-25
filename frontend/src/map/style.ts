import type { ExpressionSpecification, LayerSpecification, StyleSpecification } from 'maplibre-gl'
import type { Network } from '@/lib/network'
import { pointerFeatures, roadFeatures } from './features'
import { palette } from './palette'

const byZoom = (far: number, near: number): ExpressionSpecification => [
  'interpolate',
  ['exponential', 1.5],
  ['zoom'],
  12,
  far,
  16,
  near,
]

const ofType = (type: string): ExpressionSpecification => ['==', ['get', 'type'], type]
const ofStyle = (style: string): ExpressionSpecification => ['==', ['get', 'style'], style]
const knownTypes = ['arterial', 'tollway', 'greenway']
const streets: ExpressionSpecification = ['!', ['in', ['get', 'type'], ['literal', knownTypes]]]
const round = { 'line-cap': 'round', 'line-join': 'round' } as const

function line(
  id: string,
  source: string,
  filter: ExpressionSpecification,
  color: string | ExpressionSpecification,
  width: ExpressionSpecification,
  dash?: number[],
): LayerSpecification {
  return {
    id,
    type: 'line',
    source,
    filter,
    layout: round,
    paint: { 'line-color': color, 'line-width': width, ...(dash && { 'line-dasharray': dash }) },
  }
}

const roadLayers: LayerSpecification[] = [
  line('street-case', 'roads', streets, palette.streetCase, byZoom(3, 13)),
  line('arterial-case', 'roads', ofType('arterial'), palette.arterialCase, byZoom(5.5, 22)),
  line('street', 'roads', streets, palette.street, byZoom(2, 10.5)),
  line('greenway', 'roads', ofType('greenway'), palette.greenway, byZoom(1.8, 5), [0.1, 2.4]),
  line('arterial', 'roads', ofType('arterial'), palette.arterial, byZoom(4, 18.5)),
  line('tollway-case', 'roads', ofType('tollway'), palette.tollwayCase, byZoom(6.5, 24)),
  line('tollway', 'roads', ofType('tollway'), palette.tollway, byZoom(4.5, 20)),
]

const anyRoad: ExpressionSpecification = ['has', 'id']

const closureLayers: LayerSpecification[] = [
  line('closure-case', 'closures', anyRoad, palette.ink, byZoom(7, 24)),
  line('closure', 'closures', anyRoad, '#ffffff', byZoom(2.5, 9), [0.1, 2]),
]

const color: ExpressionSpecification = ['get', 'color']

const routeLayers: LayerSpecification[] = [
  line('route-before', 'routes', ofStyle('before'), color, byZoom(2.6, 6), [0.1, 2.2]),
  line('route-other-case', 'routes', ofStyle('other'), '#ffffff', byZoom(6, 13)),
  line('route-other', 'routes', ofStyle('other'), color, byZoom(3, 8)),
  line('route-main-case', 'routes', ofStyle('main'), '#ffffff', byZoom(9, 18)),
  line('route-main', 'routes', ofStyle('main'), color, byZoom(5.5, 12)),
]

const interactionLayers: LayerSpecification[] = [
  line('road-type', 'roads', ofType(''), palette.brand, byZoom(4, 14)),
  line('road-hover', 'roads', ['==', ['get', 'id'], ''], palette.ink, byZoom(6, 18)),
  {
    id: 'road-target',
    type: 'line',
    source: 'roads',
    paint: { 'line-color': '#000000', 'line-opacity': 0, 'line-width': 18 },
  },
]

const pointLayers: LayerSpecification[] = [
  {
    id: 'visited',
    type: 'circle',
    source: 'visited',
    paint: { 'circle-radius': byZoom(3.2, 9), 'circle-color': palette.brand, 'circle-stroke-color': '#ffffff', 'circle-stroke-width': 1 },
  },
  {
    id: 'pointer',
    type: 'circle',
    source: 'pointer',
    paint: {
      'circle-radius': 7,
      'circle-color': '#ffffff',
      'circle-stroke-color': palette.ink,
      'circle-stroke-width': 4,
    },
  },
]

const backdropLayer = (kind: 'water' | 'park'): LayerSpecification => ({
  id: kind,
  type: 'fill',
  source: 'backdrop',
  filter: ['==', ['get', 'kind'], kind],
  paint: { 'fill-color': palette[kind] },
})

const empty = pointerFeatures(null)

export function createStyle(network: Network): StyleSpecification {
  return {
    version: 8,
    sources: {
      backdrop: { type: 'geojson', data: network.backdrop ?? empty },
      roads: { type: 'geojson', data: roadFeatures(network), tolerance: 0.1 },
      visited: { type: 'geojson', data: empty },
      routes: { type: 'geojson', data: empty, tolerance: 0.1 },
      closures: { type: 'geojson', data: empty, tolerance: 0.1 },
      pointer: { type: 'geojson', data: empty },
    },
    layers: [
      { id: 'land', type: 'background', paint: { 'background-color': palette.land } },
      backdropLayer('water'),
      backdropLayer('park'),
      ...roadLayers,
      ...closureLayers,
      ...routeLayers,
      ...interactionLayers,
      ...pointLayers,
    ],
  }
}
