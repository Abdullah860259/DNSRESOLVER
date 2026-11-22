import { useMemo } from 'react';
import { Terminal } from '../common/Icons';
import { CopyButton } from '../common/CopyButton';

export interface RawJsonViewProps {
  data: unknown;
}

/**
 * Renders the formatted raw JSON response with a sharp high-contrast frame.
 */
export function RawJsonView({ data }: RawJsonViewProps) {
  const formatted = useMemo(() => JSON.stringify(data, null, 2), [data]);

  return (
    <div className="overflow-hidden rounded-none border-2 border-white bg-black shadow-[4px_4px_0px_0px_#ffffff]">
      <div className="flex items-center justify-between border-b-2 border-white bg-zinc-950 px-4 py-2.5">
        <div className="flex items-center gap-2 text-xs font-bold uppercase tracking-wider text-white">
          <Terminal className="h-3.5 w-3.5 text-yellow-400" />
          <span>Response Payload (application/json)</span>
        </div>
        <CopyButton text={formatted} label="Copy JSON" />
      </div>
      <pre className="max-h-[520px] overflow-auto p-4 font-mono text-xs leading-relaxed text-lime-400 sm:text-[13px]">
        <code>{formatted}</code>
      </pre>
    </div>
  );
}
