import { useMemo } from 'react'
import type { Plan } from '@/engine/types'
import { samePath } from '@/lib/route'
import type { Trip } from '@/lib/trip'
import { palette, routeColors } from '@/map/palette'
import type { Scene, SceneRoute } from '@/map/scene'
import { useScene } from '@/map/scene-context'

function toSceneRoutes(plan: Plan | undefined, selected: number): SceneRoute[] {
  if (!plan) return []
  const { before, routes } = plan
  const detour = before && !routes.some((route) => samePath(route, before))
  const drawn = routes.map(
    (route, index): SceneRoute => ({
      nodes: route.nodes,
      color: routeColors[route.kinds[0]],
      style: index === selected ? 'main' : 'other',
    }),
  )
  return detour ? [...drawn, { nodes: before.nodes, color: palette.ink, style: 'before' }] : drawn
}

export function usePlanScene(trip: Trip, plan: Plan | undefined, selected: number, picking: boolean) {
  const { from, to, closed, setFrom, setTo, toggleClosed } = trip
  const routes = useMemo(() => toSceneRoutes(plan, selected), [plan, selected])
  const scene = useMemo<Scene>(
    () => ({
      routes,
      closed,
      from,
      to,
      picking,
      onRoadPick: toggleClosed,
      onMoveFrom: setFrom,
      onMoveTo: setTo,
    }),
    [routes, closed, from, to, picking, toggleClosed, setFrom, setTo],
  )
  useScene(scene)
}
