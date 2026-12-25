import type { FilterSpecification, Map as MapLibre, MapLayerMouseEvent } from 'maplibre-gl'
import { useEffect, useState } from 'react'
import type { Scene } from './scene'

const target = 'road-target'
const hovered = (id: string): FilterSpecification => ['==', ['get', 'id'], id]

export function useRoadPicking(map: MapLibre | null, { picking, onRoadPick }: Scene): string | null {
  const [road, setRoad] = useState<string | null>(null)

  useEffect(() => {
    if (!map || !picking) return
    const canvas = map.getCanvas()
    const idOf = (event: MapLayerMouseEvent) => (event.features?.[0]?.properties.id as string | undefined) ?? null
    const show = (id: string | null) => {
      canvas.style.cursor = id ? 'pointer' : 'crosshair'
      map.setFilter('road-hover', hovered(id ?? ''))
      setRoad(id)
    }
    const move = (event: MapLayerMouseEvent) => show(idOf(event))
    const leave = () => show(null)
    const pick = (event: MapLayerMouseEvent) => {
      const id = idOf(event)
      if (id) onRoadPick?.(id)
    }
    show(null)
    map.on('mousemove', target, move)
    map.on('mouseleave', target, leave)
    map.on('click', target, pick)
    return () => {
      map.off('mousemove', target, move)
      map.off('mouseleave', target, leave)
      map.off('click', target, pick)
      show(null)
      canvas.style.cursor = ''
    }
  }, [map, picking, onRoadPick])

  return road
}
