import { Marker } from 'maplibre-gl'

const base = 'grid place-items-center rounded-full border-3 border-white shadow-[0_1px_3px_rgb(0_0_0/0.35)]'

function element(className: string, content = ''): HTMLElement {
  const node = document.createElement('div')
  node.className = className
  node.innerHTML = content
  return node
}

const dragHint = (node: HTMLElement, label: string) => {
  node.title = label
  node.setAttribute('aria-label', label)
  return node
}

export const createStartMarker = () =>
  new Marker({
    draggable: true,
    element: dragHint(
      element(`${base} size-7 bg-brand cursor-grab active:cursor-grabbing`, '<i class="size-2.5 rounded-full bg-white"></i>'),
      'Start. Drag to move it.',
    ),
  })

export const createEndMarker = () =>
  new Marker({
    draggable: true,
    element: dragHint(
      element(`${base} size-7 bg-ink cursor-grab active:cursor-grabbing`, '<i class="size-2.5 bg-white"></i>'),
      'Destination. Drag to move it.',
    ),
  })

export const createClosureMarker = () =>
  new Marker({
    element: element(
      `${base} size-7 bg-[#21211f] pointer-events-none`,
      '<svg viewBox="0 0 12 12" class="size-3" fill="none" stroke="#fff" stroke-width="2.4" stroke-linecap="round"><path d="M2 2l8 8M10 2l-8 8"/></svg>',
    ),
  })

export function createPlaceMarker(name: string) {
  const node = element(
    'pointer-events-none text-[13px] font-semibold text-ink-soft [text-shadow:0_0_3px_var(--color-land),0_0_3px_var(--color-land),0_0_3px_var(--color-land)]',
  )
  node.textContent = name
  return new Marker({ element: node, anchor: 'top', offset: [0, 8] })
}
