import type { AlgorithmName } from '@/engine/types'

interface AlgorithmInfo {
  name: string
  summary: string
}

export const algorithms: Record<AlgorithmName, AlgorithmInfo> = {
  dijkstra: { name: 'Dijkstra', summary: 'Spreads evenly in every direction from the start.' },
  astar: { name: 'A*', summary: 'Prefers junctions that lie closer to the destination.' },
  bidirectional: { name: 'Bidirectional', summary: 'Searches from both ends until the two meet.' },
}
