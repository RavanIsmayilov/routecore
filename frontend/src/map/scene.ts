import type { Position } from 'geojson'
import type { RoadType } from '@/engine/types'

export interface SceneRoute {
  nodes: string[]
  color: string
  style: 'main' | 'other' | 'before'
}

export interface Scene {
  routes: SceneRoute[]
  closed: string[]
  from?: string
  to?: string
  visited?: { nodes: string[]; color: string }
  highlightedType?: RoadType | null
  picking?: boolean
  onRoadPick?: (id: string) => void
  onMoveFrom?: (id: string) => void
  onMoveTo?: (id: string) => void
}

export type Pointer = Position | null

export const emptyScene: Scene = { routes: [], closed: [] }
