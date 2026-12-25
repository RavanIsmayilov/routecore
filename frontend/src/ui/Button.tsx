import type { ComponentProps } from 'react'

const variants = {
  primary: 'border-brand-deep bg-brand-deep text-white hover:bg-brand-press hover:border-brand-press',
  outline: 'border-line-strong bg-[#fafafa] text-[#21211f] hover:bg-line',
  plain: 'border-transparent text-ink-soft hover:text-ink hover:bg-paper',
}

const sizes = { md: 'h-11 px-5', sm: 'h-9 px-3.5' }

interface ButtonProps extends ComponentProps<'button'> {
  variant?: keyof typeof variants
  size?: keyof typeof sizes
}

export function Button({ variant = 'outline', size = 'md', className = '', ...props }: ButtonProps) {
  return (
    <button
      type="button"
      className={`inline-flex shrink-0 items-center justify-center gap-2 rounded-card border font-semibold whitespace-nowrap transition-colors duration-150 disabled:opacity-50 ${variants[variant]} ${sizes[size]} ${className}`}
      {...props}
    />
  )
}
