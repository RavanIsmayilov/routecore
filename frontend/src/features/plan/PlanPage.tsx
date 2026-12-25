import { useQuery } from '@tanstack/react-query'
import { useState } from 'react'
import { planQuery } from '@/engine/queries'
import { usePage } from '@/layout/AppLayout'
import { Page } from '@/layout/Page'
import { junctionName } from '@/lib/network'
import { toRequest } from '@/lib/trip'
import { routeColors } from '@/map/palette'
import { Button } from '@/ui/Button'
import { Message } from '@/ui/Message'
import { ClosureNotice } from './ClosureNotice'
import { RouteDetails } from './RouteDetails'
import { RouteOptions } from './RouteOptions'
import { TripForm } from './TripForm'
import { usePlanScene } from './use-plan-scene'

export function PlanPage() {
  const { network, trip } = usePage()
  const [choice, setChoice] = useState(0)
  const [picking, setPicking] = useState(false)
  const { data: plan, error } = useQuery(planQuery(toRequest(trip)))
  const selected = Math.min(choice, Math.max(0, (plan?.routes.length ?? 1) - 1))
  const route = plan?.routes[selected]
  usePlanScene(trip, plan, selected, picking)

  const togglePicking = () => {
    if (!picking) window.scrollTo({ top: 0, behavior: 'smooth' })
    setPicking(!picking)
  }

  return (
    <Page
      title={`${junctionName(network, trip.from)} to ${junctionName(network, trip.to)}`}
      action={
        <Button
          variant={picking ? 'outline' : 'primary'}
          className="w-full"
          aria-pressed={picking}
          onClick={togglePicking}
        >
          {picking ? 'Done closing roads' : 'Close a road'}
        </Button>
      }
      footer={route && <RouteDetails network={network} route={route} color={routeColors[route.kinds[0]]} />}
    >
      <TripForm network={network} trip={trip} />
      {error && <Message title="The route could not be planned">{error.message}</Message>}
      {plan && plan.routes.length > 0 && (
        <RouteOptions routes={plan.routes} selected={selected} onSelect={setChoice} />
      )}
      {plan && plan.routes.length === 0 && trip.closed.length === 0 && (
        <Message title="No way through">Nothing connects these two places. Pick another one.</Message>
      )}
      {plan && trip.closed.length > 0 && (
        <ClosureNotice closedCount={trip.closed.length} plan={plan} onReopen={() => trip.setClosed([])} />
      )}
    </Page>
  )
}
