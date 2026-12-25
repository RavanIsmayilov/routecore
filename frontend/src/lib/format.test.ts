import { expect, test } from 'vitest'
import { formatCount, formatDistance, formatDuration, formatKinds } from './format'

test('durations use the units that fit', () => {
  expect(formatDuration(45.2)).toBe('45 s')
  expect(formatDuration(119.7)).toBe('2 min 00 s')
  expect(formatDuration(3905)).toBe('1 h 05 min')
})

test('distances switch from metres to kilometres', () => {
  expect(formatDistance(214)).toBe('210 m')
  expect(formatDistance(6749)).toBe('6.7 km')
})

test('kinds read as one sentence', () => {
  expect(formatKinds(['fastest'])).toBe('Fastest')
  expect(formatKinds(['fastest', 'no_tolls', 'shortest'])).toBe('Fastest, no tolls and shortest')
})

test('counts agree with their noun', () => {
  expect(formatCount(1, 'section')).toBe('1 section')
  expect(formatCount(3, 'section')).toBe('3 sections')
})
