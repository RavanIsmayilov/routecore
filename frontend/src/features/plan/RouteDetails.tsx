import { useState } from 'react'
import type { Route } from '@/engine/types'
import { downloadJson, routeToGeoJson } from '@/lib/download'
import type { Network } from '@/lib/network'
import { Button } from '@/ui/Button'
import { Tabs } from '@/ui/Tabs'
import { Directions } from './Directions'
import { SpeedProfile } from './SpeedProfile'

type View = 'speed' | 'directions'

const views: { value: View; label: string }[] = [
  { value: 'speed', label: 'Speed along the route' },
  { value: 'directions', label: 'Directions' },
]

interface RouteDetailsProps {
  network: Network
  route: Route
  color: string
}

export function RouteDetails({ network, route, color }: RouteDetailsProps) {
  const [view, setView] = useState<View>('speed')
  return (
    <div className="px-4 pt-3 pb-4 md:px-8">
      <div className="mb-2 flex flex-wrap items-center justify-between gap-x-6 gap-y-2">
        <Tabs label="Route details" value={view} options={views} onChange={setView} />
        <Button size="sm" onClick={() => downloadJson('route.geojson', routeToGeoJson(network, route))}>
          Export GeoJSON
        </Button>
      </div>
      <div className="md:min-h-39">
        {view === 'speed' ? (
          <SpeedProfile network={network} route={route} color={color} />
        ) : (
          <Directions route={route} />
        )}
      </div>
    </div>
  )
}
