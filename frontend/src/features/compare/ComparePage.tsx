import { useQuery } from '@tanstack/react-query'
import { useMemo, useState } from 'react'
import { compareQuery } from '@/engine/queries'
import type { AlgorithmName, Comparison, Preference } from '@/engine/types'
import { usePage } from '@/layout/AppLayout'
import { Page } from '@/layout/Page'
import { formatDistance, formatDuration } from '@/lib/format'
import { junctionName } from '@/lib/network'
import { toRequest } from '@/lib/trip'
import { palette } from '@/map/palette'
import type { Scene } from '@/map/scene'
import { useScene } from '@/map/scene-context'
import { Button } from '@/ui/Button'
import { Message } from '@/ui/Message'
import { Tabs } from '@/ui/Tabs'
import { AlgorithmList } from './AlgorithmList'
import { algorithms } from './algorithms'

const preferences: { value: Preference; label: string }[] = [
  { value: 'shortest', label: 'Shortest route' },
  { value: 'fastest', label: 'Fastest route' },
]

function headline({ results }: Comparison): string {
  const best = results.reduce((left, right) => (right.explored_nodes < left.explored_nodes ? right : left))
  return `${algorithms[best.algorithm].name} checks the fewest junctions`
}

export function ComparePage() {
  const { network, trip } = usePage()
  const [preference, setPreference] = useState<Preference>('shortest')
  const [selected, setSelected] = useState<AlgorithmName>('astar')
  const [replay, setReplay] = useState(0)
  const { data: comparison, error } = useQuery(compareQuery({ ...toRequest(trip), preference }))
  const run = comparison?.results.find((result) => result.algorithm === selected)
  const { from, to, closed, setFrom, setTo } = trip

  const scene = useMemo<Scene>(
    () => ({
      routes: run?.found ? [{ nodes: run.nodes, color: palette.ink, style: 'other' }] : [],
      closed,
      from,
      to,
      visited: run && { nodes: run.visited, color: palette.brand },
      onMoveFrom: setFrom,
      onMoveTo: setTo,
    }),
    [run, closed, from, to, setFrom, setTo, replay],
  )
  useScene(scene)

  return (
    <Page
      title={comparison ? headline(comparison) : 'Compare algorithms'}
      action={
        <Button className="w-full" onClick={() => setReplay(replay + 1)}>
          Play the search again
        </Button>
      }
    >
      <p className="text-ink-soft">
        All three find an equally good way from {junctionName(network, from)} to {junctionName(network, to)}. They differ in
        how much of the city they look at. Orange dots are the junctions each one checked.
      </p>
      <Tabs label="Route to find" value={preference} options={preferences} onChange={setPreference} />
      {error && <Message title="The comparison did not run">{error.message}</Message>}
      {comparison && <AlgorithmList comparison={comparison} selected={selected} onSelect={setSelected} />}
      {comparison && run && (
        <p className="text-ink-soft">
          {run.found
            ? `The route is ${formatDistance(run.distance_meters)} and takes ${formatDuration(run.estimated_seconds)}. This network has ${comparison.node_count} junctions.`
            : 'Nothing connects these two places right now.'}
        </p>
      )}
    </Page>
  )
}
