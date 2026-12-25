import type { RoutingClient } from './types'

async function request<T>(operation: string, body?: unknown): Promise<T> {
  const response = await fetch(`/api/${operation}`, {
    method: body === undefined ? 'GET' : 'POST',
    headers: body === undefined ? undefined : { 'Content-Type': 'application/json' },
    body: body === undefined ? undefined : JSON.stringify(body),
  })
  const document = await response.json().catch(() => null)
  if (!response.ok) throw new Error(document?.error ?? 'The routing server did not answer')
  return document as T
}

export const httpClient: RoutingClient = {
  network: () => request('network'),
  plan: (body) => request('plan', body),
  compare: (body) => request('compare', body),
  nearest: (body) => request('nearest', body),
}
