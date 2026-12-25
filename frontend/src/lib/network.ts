import type { Position } from 'geojson'
import type { Junction, Mode, NetworkDocument, Road } from '@/engine/types'

export interface Network extends NetworkDocument {
  junctions: Map<string, Junction>
  roads: Map<string, Road>
  places: Junction[]
  bounds: [number, number, number, number]
}

const hasPosition = (junction: Junction) => junction.lat !== null && junction.lon !== null

function boundsOf(nodes: Junction[]): Network['bounds'] {
  const placed = nodes.filter(hasPosition)
  const longitudes = placed.map((node) => node.lon as number)
  const latitudes = placed.map((node) => node.lat as number)
  return [Math.min(...longitudes), Math.min(...latitudes), Math.max(...longitudes), Math.max(...latitudes)]
}

export function createNetwork(document: NetworkDocument): Network {
  const flagged = document.nodes.filter((node) => node.place)
  return {
    ...document,
    junctions: new Map(document.nodes.map((node) => [node.id, node])),
    roads: new Map(document.edges.map((edge) => [edge.id, edge])),
    places: flagged.length > 1 ? flagged : document.nodes,
    bounds: boundsOf(document.nodes),
  }
}

export function farthestPlace(network: Network, from: Junction): Junction {
  const gap = (junction: Junction) =>
    Math.hypot((junction.lon ?? 0) - (from.lon ?? 0), (junction.lat ?? 0) - (from.lat ?? 0))
  return network.places.reduce((best, place) => (gap(place) > gap(best) ? place : best), from)
}

export function positionOf(network: Network, id: string): Position | null {
  const junction = network.junctions.get(id)
  return junction && hasPosition(junction) ? [junction.lon as number, junction.lat as number] : null
}

export function lineOf(network: Network, nodes: string[]): Position[] {
  return nodes.flatMap((id) => {
    const position = positionOf(network, id)
    return position ? [position] : []
  })
}

export const junctionName = (network: Network, id: string) => network.junctions.get(id)?.name ?? id

export function junctionsFor(network: Network, mode: Mode): Junction[] {
  const reachable = new Set(
    network.edges.filter((edge) => edge.modes.includes(mode)).flatMap((edge) => [edge.from, edge.to]),
  )
  const byName = new Map<string, Junction>()
  for (const node of [...network.places, ...network.nodes]) {
    if (reachable.has(node.id) && !byName.has(node.name)) byName.set(node.name, node)
  }
  return [...byName.values()]
}

export function roadsByName(roads: Iterable<Road>): Map<string, Road[]> {
  return Map.groupBy(roads, (road) => road.name)
}

export const sectionLabel = (network: Network, road: Road) =>
  `${junctionName(network, road.from)} to ${junctionName(network, road.to)}`
