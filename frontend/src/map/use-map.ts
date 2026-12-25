import { Map as MapLibre, NavigationControl, setWorkerUrl } from 'maplibre-gl'
import workerUrl from 'maplibre-gl/dist/maplibre-gl-worker.mjs?worker&url'
import { type RefObject, useEffect, useState } from 'react'
import type { Network } from '@/lib/network'
import { createStyle } from './style'

setWorkerUrl(workerUrl)

export function useMap(container: RefObject<HTMLDivElement | null>, network: Network): MapLibre | null {
  const [ready, setReady] = useState<MapLibre | null>(null)

  useEffect(() => {
    if (!container.current) return
    const map = new MapLibre({
      container: container.current,
      style: createStyle(network),
      bounds: network.bounds,
      fitBoundsOptions: { padding: 24 },
      minZoom: 10,
      maxZoom: 17,
      attributionControl: false,
      dragRotate: false,
      pitchWithRotate: false,
      cooperativeGestures: window.matchMedia('(pointer: coarse)').matches,
    })
    map.touchZoomRotate.disableRotation()
    map.addControl(new NavigationControl({ showCompass: false }), 'top-right')
    map.once('load', () => setReady(map))
    return () => {
      setReady(null)
      map.remove()
    }
  }, [container, network])

  return ready
}
