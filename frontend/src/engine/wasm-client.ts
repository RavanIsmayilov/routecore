import backdropUrl from '../../../examples/networks/harbor-city.backdrop.json?url'
import networkUrl from '../../../examples/networks/harbor-city.json?url'
import type { RoutingClient } from './types'
import createModule, { type Engine } from './wasm/routecore.js'
import wasmUrl from './wasm/routecore.wasm?url'

type Answer<T> = { data: T; error?: never } | { data?: never; error: string }

const readText = async (url: string) => {
  const response = await fetch(url)
  if (!response.ok) throw new Error('The road network could not be loaded')
  return response.text()
}

async function startEngine(): Promise<Engine> {
  const [module, network, backdrop] = await Promise.all([
    createModule({ locateFile: () => wasmUrl }),
    readText(networkUrl),
    readText(backdropUrl),
  ])
  return new module.Engine(network, backdrop)
}

let engine: Promise<Engine> | undefined

async function call<T>(operation: string, body: unknown = {}): Promise<T> {
  engine ??= startEngine()
  const answer = JSON.parse((await engine).call(operation, JSON.stringify(body))) as Answer<T>
  if (answer.error !== undefined) throw new Error(answer.error)
  return answer.data
}

export const wasmClient: RoutingClient = {
  network: () => call('network'),
  plan: (body) => call('plan', body),
  compare: (body) => call('compare', body),
  nearest: (body) => call('nearest', body),
}
