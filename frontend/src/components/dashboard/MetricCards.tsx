import type { DnsResponse } from '../../types/dns';
import { Activity, CheckCircle2, Globe, Server, XCircle } from '../common/Icons';
import { CopyButton } from '../common/CopyButton';
import { getStatusBadgeClasses } from '../../utils/badges';

export interface MetricCardsProps {
  response: DnsResponse;
  activeDomain: string;
}

export function MetricCards({ response, activeDomain }: MetricCardsProps) {
  const statusStyles = getStatusBadgeClasses(response?.status);
  const isCacheHit = response.cacheHit;
  const displayDomain = String(response?.domain || activeDomain);
  const displayHops = response?.hops ?? (Array.isArray(response?.requests) ? response.requests.length : 0);
  const isSuccess = String(response?.status || '').toLowerCase() === 'success';

  return (
    <div className="grid grid-cols-1 gap-4 sm:grid-cols-2 lg:grid-cols-4">
      {/* Domain Card */}
      <div className="rounded-none border-2 border-white bg-zinc-950 p-4 shadow-[4px_4px_0px_0px_#ffffff]">
        <div className="flex items-center gap-2 text-xs font-black uppercase tracking-wider text-zinc-400">
          <Globe className="h-3.5 w-3.5 text-cyan-400" />
          <span>Domain</span>
        </div>
        <p
          className="mt-2 truncate font-mono text-base font-black text-white"
          title={displayDomain}
        >
          {displayDomain}
        </p>
      </div>

      {/* Resolved IP Card with Copy Button */}
      <div className="rounded-none border-2 border-cyan-400 bg-zinc-950 p-4 shadow-[4px_4px_0px_0px_#22d3ee]">
        <div className="flex items-center justify-between gap-2">
          <div className="flex items-center gap-2 text-xs font-black uppercase tracking-wider text-cyan-400">
            <Server className="h-3.5 w-3.5" />
            <span>Resolved IP</span>
          </div>
          {response?.ip && <CopyButton text={response.ip} />}
        </div>
        <p className="mt-2 truncate font-mono text-base font-black text-cyan-400">
          {String(response?.ip || 'N/A')}
        </p>
      </div>

      {/* Total Hops Card */}
      {!isCacheHit ? (<div className="rounded-none border-2 border-yellow-400 bg-zinc-950 p-4 shadow-[4px_4px_0px_0px_#facc15]">
        <div className="flex items-center gap-2 text-xs font-black uppercase tracking-wider text-yellow-400">
          <Activity className="h-3.5 w-3.5" />
          <span>Total Hops</span>
        </div>
        <div className="mt-2 flex items-baseline gap-1.5">
          <span className="font-mono text-2xl font-black text-white">
            {displayHops}
          </span>
          <span className="font-mono text-xs font-bold uppercase text-yellow-400">
            requests
          </span>
        </div>
      </div>) : (<div className="rounded-none border-2 border-green-400 bg-zinc-950 p-4 shadow-[4px_4px_0px_0px_#10b981]">
        <div className="flex items-center gap-2 text-xs font-black uppercase tracking-wider text-green-400">
          <CheckCircle2 className="h-3.5 w-3.5" />
          <span>Proxy Cache</span>
        </div>
        <p className="mt-2 font-mono text-sm font-black uppercase text-white">Cache hit</p>
      </div>)}

      {/* Status Card */}
      <div className="rounded-none border-2 border-lime-400 bg-zinc-950 p-4 shadow-[4px_4px_0px_0px_#a3e635]">
        <div className="flex items-center gap-2 text-xs font-black uppercase tracking-wider text-lime-400">
          {isSuccess ? (
            <CheckCircle2 className="h-3.5 w-3.5 text-lime-400" />
          ) : (
            <XCircle className="h-3.5 w-3.5 text-red-500" />
          )}
          <span>Status</span>
        </div>
        <div className="mt-2">
          <span
            className={`inline-flex items-center gap-1.5 rounded-none border-2 px-2.5 py-0.5 font-mono text-xs font-black uppercase tracking-wider ${statusStyles.bg}`}
          >
            <span className={`h-2 w-2 rounded-none ${statusStyles.innerDot}`} />
            {String(response?.status || 'unknown')}
          </span>
        </div>
      </div>
    </div>
  );
}
