import { useSuspenseQuery } from '@tanstack/react-query'
import { lazy, Suspense } from 'react'
import { Outlet, useOutletContext } from 'react-router'
import { networkQuery } from '@/engine/queries'
import type { Network } from '@/lib/network'
import { type Trip, useTrip } from '@/lib/trip'
import { SceneProvider } from '@/map/scene-context'
import { Header } from './Header'

const RoadMap = lazy(() => import('@/map/RoadMap'))

interface PageContext {
  network: Network
  trip: Trip
}

export const usePage = () => useOutletContext<PageContext>()

export function AppLayout() {
  const { data: network } = useSuspenseQuery(networkQuery)
  const trip = useTrip(network)
  return (
    <SceneProvider>
      <div className="flex min-h-full flex-col md:h-full">
        <Header />
        <div className="grid min-h-0 flex-1 md:grid-cols-[minmax(320px,400px)_1fr] md:grid-rows-[1fr_auto]">
          <div className="h-[46vh] md:col-start-2 md:row-start-1 md:h-auto md:min-h-0">
            <Suspense fallback={<div className="h-full bg-land" />}>
              <RoadMap network={network} mode={trip.mode} />
            </Suspense>
          </div>
          <Outlet context={{ network, trip } satisfies PageContext} />
        </div>
      </div>
    </SceneProvider>
  )
}
