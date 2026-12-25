import { Combobox, ComboboxInput, ComboboxOption, ComboboxOptions } from '@headlessui/react'
import { useMemo, useRef, useState } from 'react'

export interface SelectOption {
  id: string
  name: string
  detail?: string
}

interface SearchSelectProps {
  label: string
  options: SelectOption[]
  value: SelectOption | null
  placeholder?: string
  onChange: (id: string) => void
}

const visibleOptions = 12

export function SearchSelect({ label, options, value, placeholder, onChange }: SearchSelectProps) {
  const input = useRef<HTMLInputElement>(null)
  const [query, setQuery] = useState('')
  const matches = useMemo(() => {
    const words = query.toLowerCase().split(/\s+/).filter(Boolean)
    return options
      .filter((option) => words.every((word) => option.name.toLowerCase().includes(word)))
      .slice(0, visibleOptions)
  }, [options, query])

  const choose = (option: SelectOption | null) => {
    if (!option) return
    onChange(option.id)
    requestAnimationFrame(() => input.current?.select())
  }

  return (
    <Combobox
      immediate
      value={value}
      by="id"
      onChange={choose}
      onClose={() => setQuery('')}
    >
      <div className="flex h-12 items-center rounded-card border border-[#8b8983] pl-3.5 focus-within:border-ink focus-within:ring-1 focus-within:ring-ink">
        <span className="w-12 shrink-0 text-ink-muted">{label}</span>
        <ComboboxInput
          ref={input}
          aria-label={label}
          autoComplete="off"
          placeholder={placeholder}
          displayValue={(option: SelectOption | null) => option?.name ?? ''}
          onChange={(event) => setQuery(event.target.value)}
          onFocus={(event) => event.target.select()}
          className="h-full min-w-0 flex-1 bg-transparent pr-3 text-base font-semibold text-ellipsis outline-none placeholder:font-normal placeholder:text-ink-muted"
        />
      </div>
      <ComboboxOptions
        anchor={{ to: 'bottom start', gap: 6, offset: -63 }}
        transition
        className="z-20 w-88 max-w-[calc(100vw-2rem)] rounded-card border border-line bg-white py-1.5 shadow-[0_8px_24px_rgb(0_0_0/0.14)] transition duration-100 data-closed:opacity-0"
      >
        {matches.map((option) => (
          <ComboboxOption
            key={option.id}
            value={option}
            className="flex cursor-pointer items-baseline justify-between gap-4 px-3.5 py-2 data-focus:bg-paper data-selected:font-bold data-selected:text-brand-deep"
          >
            <span>{option.name}</span>
            {option.detail && <span className="shrink-0 text-sm font-normal text-ink-muted">{option.detail}</span>}
          </ComboboxOption>
        ))}
        {matches.length === 0 && <p className="px-3.5 py-2 text-ink-muted">Nothing matches “{query}”</p>}
      </ComboboxOptions>
    </Combobox>
  )
}
