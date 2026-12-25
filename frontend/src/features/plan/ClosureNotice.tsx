import type { Plan } from '@/engine/types'
import { formatCount, formatDuration } from '@/lib/format'
import { Button } from '@/ui/Button'
import { Message } from '@/ui/Message'

interface ClosureNoticeProps {
  closedCount: number
  plan: Plan
  onReopen: () => void
}

function describeEffect({ before, routes }: Plan, closedCount: number): string {
  const fastest = routes[0]
  if (!before || !fastest) return 'Reopen a road to bring the route back.'
  const lost = Math.round(fastest.estimated_seconds) - Math.round(before.estimated_seconds)
  if (lost <= 0) return `The fastest route does not use ${closedCount === 1 ? 'it' : 'them'}, so nothing changes.`
  return `The fastest route goes around and takes ${formatDuration(lost)} longer. The dotted line is the way it went before.`
}

export function ClosureNotice({ closedCount, plan, onReopen }: ClosureNoticeProps) {
  return (
    <Message title={`${formatCount(closedCount, 'road section')} closed`}>
      <p>{describeEffect(plan, closedCount)}</p>
      <Button size="sm" className="mt-3" onClick={onReopen}>
        {closedCount === 1 ? 'Reopen it' : 'Reopen all'}
      </Button>
    </Message>
  )
}
