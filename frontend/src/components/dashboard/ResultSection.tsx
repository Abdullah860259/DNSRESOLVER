import { useState } from 'react';
import type { QueryRecord } from '../../types/dns';
import { Code, Network, RefreshCw } from '../common/Icons';
import { MetricCards } from './MetricCards';
import { HopTraceTimeline } from './HopTraceTimeline';
import { RawJsonView } from './RawJsonView';
import { formatRelativeTime } from '../../utils/formatters';

export interface ResultSectionProps {
  activeRecord: QueryRecord;
  nowTick: number;
  onRerunQuery: (domain: string) => void;
}

export function ResultSection({
  activeRecord,
  nowTick,
  onRerunQuery,
}: ResultSectionProps) {
  const [activeTab, setActiveTab] = useState<'trace' | 'json'>('trace');
  const res = activeRecord.response;
  const requestCount = Array.isArray(res?.requests) ? res.requests.length : 0;

  return (
    <div className="space-y-6 pb-8">
      {/* Context Meta Bar */}
      <div className="flex flex-wrap items-center justify-between gap-2 border-y-2 border-zinc-800 py-2.5 text-xs">
        <div className="flex flex-wrap items-center gap-2">
          <span
            className={`inline-flex items-center gap-1.5 rounded-none border-2 px-2.5 py-0.5 font-mono text-[11px] font-black uppercase tracking-wider ${activeRecord.source === 'demo'
              ? 'border-yellow-400 bg-yellow-400 text-black'
              : 'border-cyan-400 bg-cyan-400 text-black'
              }`}
          >
            {activeRecord.source === 'demo' ? 'Demo Response' : 'Live Resolver'}
          </span>
          {activeRecord.loadedFromHistory && (
            <span className="rounded-none border-2 border-white bg-black px-2.5 py-0.5 font-mono text-[11px] font-bold uppercase text-white">
              Cached History
            </span>
          )}
          {activeRecord.source === 'live' && (
            <span
              className={`rounded-none border-2 px-2.5 py-0.5 font-mono text-[11px] font-black uppercase ${
                res.cacheHit
                  ? 'border-yellow-400 bg-yellow-400 text-black'
                  : 'border-green-400 bg-green-400 text-black'
              }`}
            >
              {res.cacheHit ? 'Proxy Cache Hit' : 'Proxy Cache Miss'}
            </span>
          )}
          <span className="font-mono font-bold text-zinc-300">
            {activeRecord.latencyMs} MS • {formatRelativeTime(activeRecord.timestamp, nowTick)}
          </span>
        </div>

        <button
          type="button"
          onClick={() => onRerunQuery(activeRecord.domain)}
          className="inline-flex items-center gap-1.5 rounded-none border-2 border-white bg-black px-3 py-1 text-xs font-black uppercase tracking-wider text-white transition-colors hover:border-cyan-400 hover:bg-cyan-400 hover:text-black"
        >
          <RefreshCw className="h-3.5 w-3.5" />
          <span>Re-run Query</span>
        </button>
      </div>

      {/* Top Summary Metric Cards */}
      <MetricCards response={res} activeDomain={activeRecord.domain} />

      {/* View Switcher Tabs: Hop Trace vs Raw JSON */}
      {!res.cacheHit && (
        <div>
          <div className="mb-5 flex items-center justify-between border-b-2 border-white pb-3">
            <div className="inline-flex border-2 border-white bg-black">
              <button
                type="button"
                onClick={() => setActiveTab('trace')}
                className={`inline-flex items-center gap-2 rounded-none px-4 py-2 font-mono text-xs font-black uppercase tracking-wider transition-colors ${activeTab === 'trace'
                  ? 'bg-yellow-400 text-black'
                  : 'bg-black text-white hover:bg-zinc-900'
                  }`}
              >
                <Network className="h-3.5 w-3.5" />
                <span>Hop Trace</span>
                <span
                  className={`rounded-none px-1.5 py-0.5 font-mono text-[10px] font-black ${activeTab === 'trace'
                    ? 'bg-black text-yellow-400'
                    : 'bg-white text-black'
                    }`}
                >
                  {requestCount}
                </span>
              </button>

              <button
                type="button"
                onClick={() => setActiveTab('json')}
                className={`inline-flex items-center gap-2 rounded-none border-l-2 border-white px-4 py-2 font-mono text-xs font-black uppercase tracking-wider transition-colors ${activeTab === 'json'
                  ? 'bg-yellow-400 text-black'
                  : 'bg-black text-white hover:bg-zinc-900'
                  }`}
              >
                <Code className="h-3.5 w-3.5" />
                <span>Raw JSON</span>
              </button>
            </div>
          </div>

          {/* Tab Content */}
          <div className="mt-4">
            {activeTab === 'trace' ? (
              <HopTraceTimeline
                requests={res?.requests}
                rootDomain={res?.domain || activeRecord.domain}
              />
            ) : (
              <RawJsonView data={res} />
            )}
          </div>
        </div>)}
      {res.cacheHit && (
        <div className="flex flex-col items-center justify-center gap-4 rounded-none border-2 border-yellow-400 bg-zinc-950 p-6 text-center shadow-[4px_4px_0px_0px_#facc15]">
          <span className="text-2xl font-black text-yellow-400">⚡</span>
          <p className="text-lg font-bold text-white">This query was served from cache.</p>
          <p className="text-sm font-mono text-zinc-400">
            The result was retrieved from the cache, so no new DNS resolution was performed.
          </p>
        </div>
      )}

    </div >
  );
}
