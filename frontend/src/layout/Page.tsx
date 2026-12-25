import type { ReactNode } from 'react'

interface PageProps {
  title: ReactNode
  children: ReactNode
  action?: ReactNode
  footer?: ReactNode
}

export function Page({ title, children, action, footer }: PageProps) {
  return (
    <>
      <main className="flex min-h-0 flex-col border-line md:col-start-1 md:row-span-2 md:row-start-1 md:border-r">
        <div className="flex min-h-0 flex-1 flex-col gap-5 p-4 md:overflow-y-auto md:p-6">
          <h1 className="text-[32px] leading-none font-bold tracking-[-0.02em] text-balance">{title}</h1>
          {children}
        </div>
        {action && <div className="border-t border-line p-4 md:px-6">{action}</div>}
      </main>
      {footer && <section className="min-w-0 border-t border-line md:col-start-2 md:row-start-2">{footer}</section>}
    </>
  )
}
