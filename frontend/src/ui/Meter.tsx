export function Meter({ share, color }: { share: number; color: string }) {
  return (
    <span className="block h-2 rounded-full bg-line">
      <span
        className="block h-full rounded-full transition-[width] duration-300"
        style={{ width: `${share * 100}%`, backgroundColor: color }}
      />
    </span>
  )
}
