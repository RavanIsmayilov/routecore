import { useMemo } from 'react'
import type { Mode } from '@/engine/types'
import { modeNames } from '@/lib/format'
import { junctionsFor, type Network } from '@/lib/network'
import type { Trip } from '@/lib/trip'
import { Button } from '@/ui/Button'
import { SearchSelect, type SelectOption } from '@/ui/SearchSelect'
import { Tabs } from '@/ui/Tabs'

const modes = Object.entries(modeNames).map(([value, label]) => ({ value: value as Mode, label }))

export function TripForm({ network, trip }: { network: Network; trip: Trip }) {
  const options = useMemo(() => junctionsFor(network, trip.mode), [network, trip.mode])
  const selected = (id: string): SelectOption | null => network.junctions.get(id) ?? null
  return (
    <div className="grid gap-2">
      <SearchSelect label="From" options={options} value={selected(trip.from)} onChange={trip.setFrom} />
      <SearchSelect label="To" options={options} value={selected(trip.to)} onChange={trip.setTo} />
      <div className="mt-1 flex items-center justify-between">
        <Tabs label="Travel by" value={trip.mode} options={modes} onChange={trip.setMode} />
        <Button variant="plain" size="sm" className="-mr-3.5" onClick={trip.swap}>
          Swap
        </Button>
      </div>
    </div>
  )
}
