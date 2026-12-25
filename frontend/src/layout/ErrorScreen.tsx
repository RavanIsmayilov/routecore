import { useQueryErrorResetBoundary } from '@tanstack/react-query'
import { useNavigate, useRouteError } from 'react-router'
import { Button } from '@/ui/Button'

export function ErrorScreen() {
  const error = useRouteError()
  const { reset } = useQueryErrorResetBoundary()
  const navigate = useNavigate()
  const retry = () => {
    reset()
    navigate(0)
  }
  return (
    <main className="mx-auto grid min-h-full max-w-md content-center gap-4 p-6">
      <h1 className="text-[32px] leading-none font-bold tracking-[-0.02em]">The map did not load</h1>
      <p className="text-ink-soft">{error instanceof Error ? error.message : 'This page does not exist.'}</p>
      <Button variant="primary" className="justify-self-start" onClick={retry}>
        Try again
      </Button>
    </main>
  )
}
