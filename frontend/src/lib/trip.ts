import { useCallback, useMemo } from 'react'
import { useSearchParams } from 'react-router'
import type { Mode, PlanRequest } from '@/engine/types'
import { farthestPlace, type Network } from '@/lib/network'

const modes: Mode[] = ['car', 'bicycle', 'walk']

const isMode = (value: string | null): value is Mode => modes.includes(value as Mode)

export interface Trip extends PlanRequest {
  setFrom: (id: string) => void
  setTo: (id: string) => void
  setMode: (mode: Mode) => void
  swap: () => void
  setClosed: (ids: string[]) => void
  toggleClosed: (id: string) => void
}

export function useTrip(network: Network): Trip {
  const [params, setParams] = useSearchParams()
  const defaults = useMemo(() => {
    const start = network.places[0]
    return { from: start?.id ?? '', to: start ? farthestPlace(network, start).id : '' }
  }, [network])
  const known = (key: string, fallback: string) => {
    const value = params.get(key)
    return value && network.junctions.has(value) ? value : fallback
  }

  const from = known('from', defaults.from)
  const to = known('to', defaults.to)
  const modeParam = params.get('mode')
  const mode = isMode(modeParam) ? modeParam : 'car'
  const closedParam = params.get('closed') ?? ''
  const closed = useMemo(
    () => closedParam.split('.').filter((id) => network.roads.has(id)),
    [closedParam, network],
  )

  const update = useCallback(
    (changes: Record<string, string>) =>
      setParams(
        (current) => {
          const next = new URLSearchParams(current)
          for (const [key, value] of Object.entries(changes)) {
            if (value) next.set(key, value)
            else next.delete(key)
          }
          return next
        },
        { replace: true },
      ),
    [setParams],
  )

  const setClosed = useCallback((ids: string[]) => update({ closed: ids.join('.') }), [update])

  return {
    from,
    to,
    mode,
    closed,
    setFrom: (id) => update({ from: id }),
    setTo: (id) => update({ to: id }),
    setMode: (value) => update({ mode: value }),
    swap: () => update({ from: to, to: from }),
    setClosed,
    toggleClosed: (id) => setClosed(closed.includes(id) ? closed.filter((item) => item !== id) : [...closed, id]),
  }
}

export const toRequest = ({ from, to, mode, closed }: Trip): PlanRequest => ({ from, to, mode, closed })
