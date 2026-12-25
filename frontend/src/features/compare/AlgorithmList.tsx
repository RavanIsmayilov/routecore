import type { AlgorithmName, AlgorithmRun, Comparison } from '@/engine/types'
import { palette } from '@/map/palette'
import { Meter } from '@/ui/Meter'
import { algorithms } from './algorithms'

interface AlgorithmListProps {
  comparison: Comparison
  selected: AlgorithmName
  onSelect: (name: AlgorithmName) => void
}

function AlgorithmRow({ run, nodeCount, active, onSelect }: { run: AlgorithmRun; nodeCount: number; active: boolean; onSelect: () => void }) {
  const { name, summary } = algorithms[run.algorithm]
  return (
    <button
      type="button"
      aria-pressed={active}
      onClick={onSelect}
      className="grid w-full gap-2 px-3 py-4 text-left transition-colors duration-150 hover:bg-paper aria-pressed:bg-paper"
    >
      <span className="flex items-baseline justify-between gap-4 text-[17px] font-semibold">
        {name}
        <span className={active ? 'text-brand-deep' : ''}>{run.explored_nodes} checked</span>
      </span>
      <Meter share={run.explored_nodes / nodeCount} color={active ? palette.brand : '#8b8983'} />
      <span className="text-sm text-ink-muted">{summary}</span>
    </button>
  )
}

export function AlgorithmList({ comparison, selected, onSelect }: AlgorithmListProps) {
  return (
    <ul className="-mx-3 border-b border-line">
      {comparison.results.map((run) => (
        <li key={run.algorithm} className="border-t border-line">
          <AlgorithmRow
            run={run}
            nodeCount={comparison.node_count}
            active={run.algorithm === selected}
            onSelect={() => onSelect(run.algorithm)}
          />
        </li>
      ))}
    </ul>
  )
}
