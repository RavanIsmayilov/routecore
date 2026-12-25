import type { RoutingClient } from './types'

export const isDemo = import.meta.env.MODE === 'demo'

const client: Promise<RoutingClient> = isDemo
  ? import('./wasm-client').then((module) => module.wasmClient)
  : import('./http-client').then((module) => module.httpClient)

export const routing: RoutingClient = {
  network: async () => (await client).network(),
  plan: async (request) => (await client).plan(request),
  compare: async (request) => (await client).compare(request),
  nearest: async (request) => (await client).nearest(request),
}

export type * from './types'
