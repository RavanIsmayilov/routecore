import { expect, test } from 'vitest'
import type { Segment } from '@/engine/types'
import { toSpeedSections, toSteps } from './route'

const segment = (name: string, distance: number, seconds: number): Segment => ({
  edge: `${name}-${distance}`,
  name,
  road_type: 'street',
  toll: false,
  distance_meters: distance,
  seconds,
})

const segments = [segment('Mill Road', 100, 10), segment('Mill Road', 50, 10), segment('Fern Street', 200, 20)]

test('consecutive sections of one street become one step', () => {
  expect(toSteps(segments)).toEqual([
    { name: 'Mill Road', distance: 150, seconds: 20, toll: false },
    { name: 'Fern Street', distance: 200, seconds: 20, toll: false },
  ])
})

test('speed sections follow each other along the route', () => {
  const sections = toSpeedSections(segments)
  expect(sections.map(({ start, end }) => [start, end])).toEqual([
    [0, 100],
    [100, 150],
    [150, 350],
  ])
  expect(sections[0]?.speed).toBeCloseTo(36)
})
