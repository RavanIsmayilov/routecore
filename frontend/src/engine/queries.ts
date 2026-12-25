import { keepPreviousData, queryOptions } from '@tanstack/react-query'
import { type CompareRequest, type PlanRequest, routing } from '@/engine'
import { createNetwork } from '@/lib/network'

export const networkQuery = queryOptions({
  queryKey: ['network'],
  queryFn: async () => createNetwork(await routing.network()),
  staleTime: Infinity,
})

export const planQuery = (request: PlanRequest) =>
  queryOptions({
    queryKey: ['plan', request],
    queryFn: () => routing.plan(request),
    placeholderData: keepPreviousData,
  })

export const compareQuery = (request: CompareRequest) =>
  queryOptions({
    queryKey: ['compare', request],
    queryFn: () => routing.compare(request),
    placeholderData: keepPreviousData,
  })
