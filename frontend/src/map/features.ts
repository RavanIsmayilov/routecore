import type { Feature, FeatureCollection, Geometry, LineString, Point, Position } from 'geojson'
import { lineOf, type Network, positionOf, roadsByName } from '@/lib/network'
import type { Pointer, Scene } from './scene'

const collection = <G extends Geometry>(features: Feature<G>[]): FeatureCollection<G> => ({
  type: 'FeatureCollection',
  features,
})

export function roadFeatures(network: Network): FeatureCollection<LineString> {
  return collection(
    network.edges.map((edge) => ({
      type: 'Feature',
      properties: { id: edge.id, type: edge.road_type, name: edge.name },
      geometry: { type: 'LineString', coordinates: lineOf(network, [edge.from, edge.to]) },
    })),
  )
}

export function routeFeatures(network: Network, scene: Scene): FeatureCollection<LineString> {
  return collection(
    scene.routes.map((route) => ({
      type: 'Feature',
      properties: { color: route.color, style: route.style },
      geometry: { type: 'LineString', coordinates: lineOf(network, route.nodes) },
    })),
  )
}

export function visitedFeatures(network: Network, scene: Scene): FeatureCollection<Point> {
  return collection(
    (scene.visited?.nodes ?? []).flatMap((id, order) => {
      const position = positionOf(network, id)
      return position
        ? [{ type: 'Feature' as const, properties: { order }, geometry: { type: 'Point' as const, coordinates: position } }]
        : []
    }),
  )
}

const closedRoads = (network: Network, scene: Scene) => scene.closed.flatMap((id) => network.roads.get(id) ?? [])

export function closureFeatures(network: Network, scene: Scene): FeatureCollection<LineString> {
  return collection(
    closedRoads(network, scene).map((road) => ({
      type: 'Feature',
      properties: { id: road.id },
      geometry: { type: 'LineString', coordinates: lineOf(network, [road.from, road.to]) },
    })),
  )
}

export function closureSigns(network: Network, scene: Scene): Position[] {
  return [...roadsByName(closedRoads(network, scene)).values()].flatMap((sections) => {
    const road = sections[Math.floor(sections.length / 2)]
    const [start, end] = road ? lineOf(network, [road.from, road.to]) : []
    return start && end ? [start.map((value, axis) => (value + (end[axis] ?? value)) / 2)] : []
  })
}

export function pointerFeatures(pointer: Pointer): FeatureCollection<Point> {
  return collection(
    pointer ? [{ type: 'Feature', properties: {}, geometry: { type: 'Point', coordinates: pointer } }] : [],
  )
}
