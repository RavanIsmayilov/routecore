import type { Map as MapLibre, Marker } from 'maplibre-gl'
import { useEffect, useRef } from 'react'
import { routing } from '@/engine'
import type { Mode } from '@/engine/types'
import { type Network, positionOf } from '@/lib/network'
import { closureSigns } from './features'
import { createClosureMarker, createEndMarker, createPlaceMarker, createStartMarker } from './markers'
import type { Scene } from './scene'

const snapRadiusMeters = 5000

type Move = ((id: string) => void) | undefined

function useEndpoint(
  map: MapLibre | null,
  network: Network,
  mode: Mode,
  id: string | undefined,
  move: Move,
  create: () => Marker,
) {
  const latest = useRef({ mode, move })
  latest.current = { mode, move }

  useEffect(() => {
    const position = id && positionOf(network, id)
    if (!map || !position) return
    const home: [number, number] = [position[0] ?? 0, position[1] ?? 0]
    const marker = create().setLngLat(home).addTo(map)
    marker.on('dragend', async () => {
      const { lat, lng } = marker.getLngLat()
      const nearest = await routing
        .nearest({ lat, lon: lng, mode: latest.current.mode, radius: snapRadiusMeters })
        .catch(() => null)
      marker.setLngLat(home)
      if (nearest) latest.current.move?.(nearest.id)
    })
    return () => {
      marker.remove()
    }
  }, [map, network, id, create])
}

function usePlaces(map: MapLibre | null, network: Network) {
  useEffect(() => {
    if (!map) return
    const markers = network.nodes
      .filter((node) => node.place)
      .flatMap((node) => {
        const position = positionOf(network, node.id)
        return position
          ? [createPlaceMarker(node.name).setLngLat([position[0] ?? 0, position[1] ?? 0]).addTo(map)]
          : []
      })
    return () => {
      for (const marker of markers) marker.remove()
    }
  }, [map, network])
}

function useClosures(map: MapLibre | null, network: Network, scene: Scene) {
  useEffect(() => {
    if (!map) return
    const markers = closureSigns(network, scene).map((position) =>
      createClosureMarker()
        .setLngLat([position[0] ?? 0, position[1] ?? 0])
        .addTo(map),
    )
    return () => {
      for (const marker of markers) marker.remove()
    }
  }, [map, network, scene.closed])
}

export function useSceneMarkers(map: MapLibre | null, network: Network, scene: Scene, mode: Mode) {
  usePlaces(map, network)
  useClosures(map, network, scene)
  useEndpoint(map, network, mode, scene.from, scene.onMoveFrom, createStartMarker)
  useEndpoint(map, network, mode, scene.to, scene.onMoveTo, createEndMarker)
}
