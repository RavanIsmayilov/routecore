import { useQuery } from '@tanstack/react-query'
import { useMemo } from 'react'
import { planQuery } from '@/engine/queries'
import type { Road } from '@/engine/types'
import { usePlanScene } from '@/features/plan/use-plan-scene'
import { usePage } from '@/layout/AppLayout'
import { Page } from '@/layout/Page'
import { formatCount, formatRoadType } from '@/lib/format'
import { junctionName, roadsByName } from '@/lib/network'
import { toRequest } from '@/lib/trip'
import { Button } from '@/ui/Button'
import { Message } from '@/ui/Message'
import { SearchSelect } from '@/ui/SearchSelect'
import { ClosedRoadList } from './ClosedRoadList'
import { DetourSummary } from './DetourSummary'

export function ClosuresPage() {
  const { network, trip } = usePage()
  const { data: plan } = useQuery(planQuery(toRequest(trip)))
  usePlanScene(trip, plan, 0, true)

  const streets = useMemo(() => roadsByName(network.edges), [network])
  const options = useMemo(
    () =>
      [...streets].map(([name, sections]) => ({
        id: name,
        name,
        detail: sections[0] && formatRoadType(sections[0].road_type),
      })),
    [streets],
  )
  const closedRoads = useMemo(
    () => trip.closed.flatMap((id) => network.roads.get(id) ?? []),
    [trip.closed, network],
  )

  const closeStreet = (name: string) => {
    const ids = streets.get(name)?.map((road) => road.id) ?? []
    trip.setClosed([...new Set([...trip.closed, ...ids])])
  }
  const reopen = (roads: Road[]) => {
    const ids = new Set(roads.map((road) => road.id))
    trip.setClosed(trip.closed.filter((id) => !ids.has(id)))
  }

  return (
    <Page
      title={closedRoads.length ? `${formatCount(closedRoads.length, 'road section')} closed` : 'All roads are open'}
      action={
        closedRoads.length > 0 && (
          <Button className="w-full" onClick={() => trip.setClosed([])}>
            Reopen all
          </Button>
        )
      }
    >
      <SearchSelect label="Close" placeholder="A whole street" options={options} value={null} onChange={closeStreet} />
      {closedRoads.length === 0 && (
        <Message title="Close something">
          Click a road on the map to close one section, or search for a street to close all of it.
        </Message>
      )}
      {closedRoads.length > 0 && (
        <>
          <section className="grid gap-3">
            <h2 className="text-[17px] font-bold">
              {junctionName(network, trip.from)} to {junctionName(network, trip.to)}
            </h2>
            {plan && <DetourSummary plan={plan} />}
          </section>
          <ClosedRoadList network={network} roads={closedRoads} onReopen={reopen} />
        </>
      )}
    </Page>
  )
}
