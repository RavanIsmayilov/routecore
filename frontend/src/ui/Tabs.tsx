interface TabsProps<T extends string> {
  label: string
  value: T
  options: { value: T; label: string }[]
  onChange: (value: T) => void
}

export function Tabs<T extends string>({ label, value, options, onChange }: TabsProps<T>) {
  return (
    <div role="group" aria-label={label} className="flex gap-5">
      {options.map((option) => (
        <button
          key={option.value}
          type="button"
          aria-pressed={option.value === value}
          onClick={() => onChange(option.value)}
          className="border-b-2 border-transparent py-1.5 font-medium text-ink-soft transition-colors duration-150 hover:text-ink aria-pressed:border-brand aria-pressed:font-bold aria-pressed:text-ink"
        >
          {option.label}
        </button>
      ))}
    </div>
  )
}
