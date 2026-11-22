export function LoadingSkeleton() {
  return (
    <div className="space-y-4">
      <div className="grid grid-cols-2 gap-3 sm:grid-cols-4">
        {[1, 2, 3, 4].map((n) => (
          <div
            key={n}
            className="h-24 animate-pulse rounded-none border-2 border-zinc-700 bg-zinc-950"
          />
        ))}
      </div>
      <div className="space-y-3 pt-2">
        {[1, 2, 3].map((n) => (
          <div
            key={n}
            className="h-20 animate-pulse rounded-none border-2 border-zinc-700 bg-zinc-950"
          />
        ))}
      </div>
    </div>
  );
}
