import { type PointerEvent, useMemo, useRef, useState } from 'react'
import type { Route } from '@/engine/types'
import { type Network, positionOf } from '@/lib/network'
import { type SpeedSection, toSpeedSections } from '@/lib/route'
import { useRoutePointer } from '@/map/scene-context'
import { useElementWidth } from './use-element-width'

const height = 104
const labelWidth = 58
const axisSteps = [1, 2, 5, 10, 25, 50]

const stepFor = (total: number, maximumTicks: number) =>
  axisSteps.find((size) => total / size <= maximumTicks) ?? Math.ceil(total / maximumTicks)

const speedTicks = (fastest: number) => {
  const step = stepFor(fastest, 4)
  return Array.from({ length: Math.floor(fastest / step) }, (_, index) => (index + 1) * step)
}

function distanceTicks(totalKm: number): number[] {
  const step = stepFor(totalKm, 8)
  return Array.from({ length: Math.floor(totalKm / step) + 1 }, (_, index) => index * step)
}

function outline(sections: SpeedSection[], x: (meters: number) => number, y: (speed: number) => number): string {
  return sections.map(({ start, end, speed }) => `${x(start)} ${y(speed)}L${x(end)} ${y(speed)}`).join('L')
}

interface SpeedProfileProps {
  network: Network
  route: Route
  color: string
}

export function SpeedProfile({ network, route, color }: SpeedProfileProps) {
  const frame = useRef<HTMLDivElement>(null)
  const frameWidth = useElementWidth(frame)
  const width = Math.max(0, frameWidth - labelWidth)
  const setPointer = useRoutePointer()
  const [active, setActive] = useState<{ x: number; section: SpeedSection } | null>(null)
  const sections = useMemo(() => toSpeedSections(route.segments), [route])
  const total = sections.at(-1)?.end ?? 0
  const fastest = Math.max(...sections.map((section) => section.speed), 1)
  const top = fastest * 1.12
  const x = (meters: number) => (total ? (meters / total) * width : 0)
  const y = (speed: number) => height - (speed / top) * height
  const line = outline(sections, x, y)

  const track = (event: PointerEvent<SVGSVGElement>) => {
    const offset = Math.max(0, Math.min(width, event.clientX - event.currentTarget.getBoundingClientRect().left))
    const meters = (offset / width) * total
    const index = sections.findIndex((section) => meters <= section.end)
    const section = sections[index]
    if (!section) return
    const from = positionOf(network, route.nodes[index] ?? '')
    const to = positionOf(network, route.nodes[index + 1] ?? '')
    const share = (meters - section.start) / (section.end - section.start || 1)
    setActive({ x: offset, section })
    if (from && to) setPointer(from.map((value, axis) => value + ((to[axis] ?? value) - value) * share))
  }

  const clear = () => {
    setActive(null)
    setPointer(null)
  }

  return (
    <div ref={frame} className="relative">
      <p className="mb-2 h-5 text-sm text-ink-muted">
        {active
          ? `${active.section.name}, ${Math.round(active.section.speed)} km/h`
          : 'Move along the chart to find the spot on the map'}
      </p>
      <svg
        role="img"
        aria-label={`Speed along the route, up to ${Math.round(fastest)} km/h`}
        width={frameWidth}
        height={height + 22}
        className="block touch-pan-y overflow-visible"
        onPointerMove={track}
        onPointerLeave={clear}
      >
        {speedTicks(fastest).map((speed) => (
          <g key={speed}>
            <line x2={width} y1={y(speed)} y2={y(speed)} className="stroke-line" />
            <text x={frameWidth} y={y(speed) + 4} textAnchor="end" className="fill-ink-muted text-xs">
              {speed} km/h
            </text>
          </g>
        ))}
        {line && (
          <>
            <path d={`M0 ${height}L${line}L${width} ${height}Z`} fill={color} fillOpacity={0.16} />
            <path d={`M${line}`} fill="none" stroke={color} strokeWidth={2.5} strokeLinejoin="round" />
          </>
        )}
        {distanceTicks(total / 1000).map((km) => (
          <text
            key={km}
            x={x(km * 1000)}
            y={height + 18}
            textAnchor={km === 0 ? 'start' : 'middle'}
            className="fill-ink-muted text-xs"
          >
            {km} km
          </text>
        ))}
        {active && <line x1={active.x} x2={active.x} y2={height} className="stroke-ink" strokeWidth={1.5} />}
        <rect width={width} height={height + 22} fill="transparent" />
      </svg>
    </div>
  )
}
