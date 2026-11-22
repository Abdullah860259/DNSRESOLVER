import type { DnsHop } from '../../types/dns';
import { CheckCircle2, ChevronRight, CornerDownRight, Network, Server } from '../common/Icons';
import { getResultBadgeClasses, getServerTypeBadgeClasses } from '../../utils/badges';

export interface HopTraceTimelineProps {
  requests?: DnsHop[];
  rootDomain: string;
}

/**
 * Renders the vertical DNS hop trace timeline for the `requests` array.
 */
export function HopTraceTimeline({ requests = [], rootDomain }: HopTraceTimelineProps) {
  if (!Array.isArray(requests) || requests.length === 0) {
    return (
      <div className="flex flex-col items-center justify-center rounded-none border-2 border-dashed border-white bg-black py-12 text-center">
        <Network className="mb-3 h-8 w-8 text-yellow-400" />
        <p className="text-sm font-bold uppercase tracking-wider text-white">
          No hop trace records returned.
        </p>
        <p className="mt-1 text-xs text-zinc-300">
          The resolver response did not include any items in the{' '}
          <code className="bg-zinc-900 px-1 py-0.5 font-mono text-yellow-400">requests</code> array.
        </p>
      </div>
    );
  }

  return (
    <div className="relative space-y-4">
      {/* Vertical hard-contrast spine connecting hops */}
      <div
        className="pointer-events-none absolute left-[19px] top-5 bottom-5 w-0.5 bg-white"
        aria-hidden="true"
      />

      {requests.map((req, idx) => {
        const hopNumber = req.hop ?? idx + 1;
        const reqResult = String(req.result || '');
        const reqDomain = String(req.domain || '');
        const isAnswered = reqResult.toLowerCase() === 'answered';
        const isSubQuery =
          rootDomain && reqDomain && reqDomain.toLowerCase() !== String(rootDomain).toLowerCase();

        return (
          <div
            key={`${hopNumber}-${req.server_ip || idx}-${idx}`}
            className="group relative flex items-start gap-3 sm:gap-4"
          >
            {/* Sharp square hop number node */}
            <div
              className={`relative z-10 flex h-10 w-10 shrink-0 items-center justify-center rounded-none border-2 font-mono text-xs font-black transition-colors ${
                isAnswered
                  ? 'border-lime-400 bg-lime-400 text-black'
                  : 'border-white bg-black text-white group-hover:border-yellow-400 group-hover:bg-yellow-400 group-hover:text-black'
              }`}
            >
              {String(hopNumber).padStart(2, '0')}
            </div>

            {/* Sharp high-contrast hop card */}
            <div
              className={`flex-1 rounded-none border-2 bg-zinc-950 p-3.5 transition-all sm:p-4 ${
                isAnswered
                  ? 'border-lime-400 shadow-[4px_4px_0px_0px_#a3e635]'
                  : 'border-white shadow-[4px_4px_0px_0px_#ffffff] group-hover:border-cyan-400 group-hover:shadow-[4px_4px_0px_0px_#22d3ee]'
              }`}
            >
              <div className="flex flex-col gap-3 sm:flex-row sm:items-center sm:justify-between">
                {/* Left: Queried Domain & Server IP */}
                <div className="min-w-0 space-y-2">
                  <div className="flex flex-wrap items-center gap-2">
                    {isSubQuery && (
                      <span
                        title="Sub-query to resolve nameserver IP"
                        className="inline-flex items-center gap-1 rounded-none border border-yellow-400 bg-yellow-400 px-1.5 py-0.5 text-[10px] font-black uppercase tracking-wider text-black"
                      >
                        <CornerDownRight className="h-3 w-3" />
                        NS Lookup
                      </span>
                    )}
                    <span className="truncate font-mono text-sm font-bold text-white">
                      {reqDomain || '—'}
                    </span>
                  </div>

                  <div className="flex flex-wrap items-center gap-x-3 gap-y-1 text-xs text-zinc-300">
                    <span className="inline-flex items-center gap-1.5">
                      <Server className="h-3.5 w-3.5 text-cyan-400" />
                      <span className="font-bold uppercase text-zinc-400">Server:</span>
                      <code className="rounded-none border border-cyan-400 bg-black px-2 py-0.5 font-mono font-bold text-cyan-400">
                        {String(req.server_ip || '—')}
                      </code>
                    </span>
                  </div>
                </div>

                {/* Right: Solid Server Type & Result Badges */}
                <div className="flex flex-wrap items-center gap-2 sm:shrink-0">
                  <span
                    className={`inline-flex items-center rounded-none border-2 px-2.5 py-1 font-mono text-[11px] font-black uppercase tracking-wider ${getServerTypeBadgeClasses(
                      req.server_type
                    )}`}
                  >
                    {String(req.server_type || 'unknown')}
                  </span>
                  <span
                    className={`inline-flex items-center gap-1.5 rounded-none border-2 px-2.5 py-1 font-mono text-[11px] font-black uppercase tracking-wider ${getResultBadgeClasses(
                      req.result
                    )}`}
                  >
                    {isAnswered ? (
                      <CheckCircle2 className="h-3.5 w-3.5" />
                    ) : (
                      <ChevronRight className="h-3.5 w-3.5" />
                    )}
                    {reqResult || 'unknown'}
                  </span>
                </div>
              </div>
            </div>
          </div>
        );
      })}
    </div>
  );
}
