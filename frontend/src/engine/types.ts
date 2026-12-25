import type { FeatureCollection, Polygon } from 'geojson'

export type Mode = 'car' | 'bicycle' | 'walk'
export type Preference = 'shortest' | 'fastest'
export type RouteKind = 'fastest' | 'no_tolls' | 'shortest'
export type RoadType = 'arterial' | 'street' | 'tollway' | 'greenway' | (string & {})
export type AlgorithmName = 'dijkstra' | 'astar' | 'bidirectional'

export interface Junction {
  id: string
  name: string
  place: boolean
  lat: number | null
  lon: number | null
}

export interface Road {
  id: string
  name: string
  from: string
  to: string
  distance_meters: number
  free_flow_seconds: number
  road_type: RoadType
  modes: Mode[]
  toll: boolean
  bidirectional: boolean
  enabled: boolean
}

export type Backdrop = FeatureCollection<Polygon, { kind: 'water' | 'park' }>

export interface NetworkDocument {
  nodes: Junction[]
  edges: Road[]
  backdrop: Backdrop | null
}

export interface Segment {
  edge: string
  name: string
  road_type: RoadType
  toll: boolean
  distance_meters: number
  seconds: number
}

export interface Route {
  found: boolean
  distance_meters: number
  estimated_seconds: number
  explored_nodes: number
  nodes: string[]
  edges: string[]
  segments: Segment[]
  warnings: string[]
  no_route_reason: string
}

export interface PlannedRoute extends Route {
  kinds: [RouteKind, ...RouteKind[]]
}

export interface Plan {
  before: Route | null
  routes: PlannedRoute[]
  no_route_reason: string
}

export interface AlgorithmRun extends Route {
  algorithm: AlgorithmName
  visited: string[]
}

export interface Comparison {
  results: AlgorithmRun[]
  node_count: number
}

export interface PlanRequest {
  from: string
  to: string
  mode: Mode
  closed: string[]
}

export interface CompareRequest extends PlanRequest {
  preference: Preference
}

export interface NearestRequest {
  lat: number
  lon: number
  mode: Mode
  radius: number
}

export interface RoutingClient {
  network(): Promise<NetworkDocument>
  plan(request: PlanRequest): Promise<Plan>
  compare(request: CompareRequest): Promise<Comparison>
  nearest(request: NearestRequest): Promise<{ id: string }>
}
