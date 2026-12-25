import type { FeatureCollection } from 'geojson'
import type { GeoJSONSource, Map as MapLibre } from 'maplibre-gl'
import { useEffect } from 'react'
import type { Network } from '@/lib/network'
import { closureFeatures, pointerFeatures, routeFeatures, visitedFeatures } from './features'
import { palette } from './palette'
import type { Pointer, Scene } from './scene'

const spreadDuration = 1400

const setData = (map: MapLibre, source: string, data: FeatureCollection) =>
  map.getSource<GeoJSONSource>(source)?.setData(data)

function useVisitedSpread(map: MapLibre | null, network: Network, scene: Scene) {
  const { visited } = scene
  useEffect(() => {
    if (!map) return
    setData(map, 'visited', visitedFeatures(network, { ...scene, visited }))
    if (!visited) return
    map.setPaintProperty('visited', 'circle-color', visited.color)
    const total = visited.nodes.length
    const instant = window.matchMedia('(prefers-reduced-motion: reduce)').matches
    const started = performance.now()
    let frame = 0
    const advance = () => {
      const progress = instant ? 1 : Math.min(1, (performance.now() - started) / spreadDuration)
      map.setFilter('visited', ['<=', ['get', 'order'], progress * total])
      if (progress < 1) frame = requestAnimationFrame(advance)
    }
    advance()
    return () => cancelAnimationFrame(frame)
  }, [map, network, visited])
}

export function useSceneLayers(map: MapLibre | null, network: Network, scene: Scene, pointer: Pointer) {
  useEffect(() => {
    if (map) setData(map, 'routes', routeFeatures(network, scene))
  }, [map, network, scene])

  useEffect(() => {
    if (map) setData(map, 'closures', closureFeatures(network, scene))
  }, [map, network, scene.closed])

  useEffect(() => {
    if (map) setData(map, 'pointer', pointerFeatures(pointer))
  }, [map, pointer])

  useEffect(() => {
    if (!map) return
    map.setFilter('road-type', ['==', ['get', 'type'], scene.highlightedType ?? ''])
    map.setPaintProperty('road-type', 'line-color', palette.brand)
  }, [map, scene.highlightedType])

  useVisitedSpread(map, network, scene)
}
