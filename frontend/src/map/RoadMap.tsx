import 'maplibre-gl/dist/maplibre-gl.css'
import { useRef } from 'react'
import type { Mode } from '@/engine/types'
import type { Network } from '@/lib/network'
import { useSceneState } from './scene-context'
import { useMap } from './use-map'
import { useRoadPicking } from './use-road-picking'
import { useSceneLayers } from './use-scene-layers'
import { useSceneMarkers } from './use-scene-markers'

export default function RoadMap({ network, mode }: { network: Network; mode: Mode }) {
  const container = useRef<HTMLDivElement>(null)
  const { scene, pointer } = useSceneState()
  const map = useMap(container, network)
  useSceneLayers(map, network, scene, pointer)
  useSceneMarkers(map, network, scene, mode)
  const hoveredRoad = useRoadPicking(map, scene)
  const hoveredName = hoveredRoad && network.roads.get(hoveredRoad)?.name

  return (
    <div className="relative h-full bg-land">
      <div ref={container} className="size-full" />
      {scene.picking && (
        <p className="absolute top-3 left-3 rounded-card bg-ink px-3 py-2 font-semibold text-white">
          {hoveredName ?? 'Click a road to close or reopen it'}
        </p>
      )}
    </div>
  )
}
