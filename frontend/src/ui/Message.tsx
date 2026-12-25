import type { ReactNode } from 'react'

export function Message({ title, children }: { title: string; children?: ReactNode }) {
  return (
    <div className="rounded-card bg-paper p-4">
      <p className="text-[17px] font-bold">{title}</p>
      <div className="mt-1 text-ink-soft">{children}</div>
    </div>
  )
}
