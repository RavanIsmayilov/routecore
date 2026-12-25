import { useMemo, useState } from 'react'
import { usePage } from '@/layout/AppLayout'
import { Page } from '@/layout/Page'
import { formatDistance } from '@/lib/format'
import type { Scene } from '@/map/scene'
import { useScene } from '@/map/scene-context'
import { RoadTypeList } from './RoadTypeList'
import { summarizeRoadTypes } from './road-types'

export function NetworkPage() {
  const { network, trip } = usePage()
  const [selected, setSelected] = useState<string | null>(null)
  const types = useMemo(() => summarizeRoadTypes(network.edges), [network])
  const total = types.reduce((sum, type) => sum + type.distance, 0)
  const scene = useMemo<Scene>(
    () => ({ routes: [], closed: trip.closed, highlightedType: selected }),
    [trip.closed, selected],
  )
  useScene(scene)

  return (
    <Page title={`${formatDistance(total)} of roads`}>
      <p className="text-ink-soft">
        {network.nodes.length} junctions joined by {network.edges.length} road sections. Choose a kind of road to see it on
        the map.
      </p>
      <RoadTypeList types={types} selected={selected} onSelect={setSelected} />
    </Page>
  )
}
