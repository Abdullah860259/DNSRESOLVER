import { useState } from 'react';
import type { QueryRecord } from '../../types/dns';
import { Clock, History, RefreshCw, Trash2, X } from '../common/Icons';
import { getStatusBadgeClasses } from '../../utils/badges';
import { formatRelativeTime } from '../../utils/formatters';

export interface HistorySidebarProps {
  history: QueryRecord[];
  activeRecord: QueryRecord | null;
  nowTick: number;
  mobileOpen: boolean;
  onCloseMobile: () => void;
  onSelectHistory: (item: QueryRecord) => void;
  onDeleteHistoryItem: (id: string) => void;
  onClearAllHistory: () => void;
  onRerunQuery: (domain: string) => void;
}

export function HistorySidebar({
  history,
  activeRecord,
  nowTick,
  mobileOpen,
  onCloseMobile,
  onSelectHistory,
  onDeleteHistoryItem,
  onClearAllHistory,
  onRerunQuery,
}: HistorySidebarProps) {
  const [confirmClearAll, setConfirmClearAll] = useState(false);

  const handleConfirmClear = () => {
    onClearAllHistory();
    setConfirmClearAll(false);
  };

  const sidebarContent = (
    <div className="flex h-full flex-col bg-black">
      {/* Sidebar Header */}
      <div className="flex items-center justify-between border-b-2 border-white px-4 py-3.5">
        <div className="flex items-center gap-2">
          <History className="h-4 w-4 text-yellow-400" />
          <h2 className="text-xs font-black uppercase tracking-widest text-white">
            Query History
          </h2>
          <span className="rounded-none border border-yellow-400 bg-yellow-400 px-1.5 py-0.5 font-mono text-[11px] font-black text-black">
            {history.length}
          </span>
        </div>

        <div className="flex items-center gap-1">
          {history.length > 0 && !confirmClearAll && (
            <button
              type="button"
              onClick={() => setConfirmClearAll(true)}
              className="rounded-none border border-red-500 bg-black px-2 py-1 text-[11px] font-bold uppercase tracking-wider text-red-500 transition-colors hover:bg-red-600 hover:text-white"
              title="Clear all history"
            >
              Clear all
            </button>
          )}
          <button
            type="button"
            onClick={onCloseMobile}
            className="rounded-none border border-white p-1 text-white hover:bg-white hover:text-black lg:hidden"
            aria-label="Close history sidebar"
          >
            <X className="h-4 w-4" />
          </button>
        </div>
      </div>

      {/* Inline two-step confirmation for Clear All */}
      {confirmClearAll && (
        <div className="flex items-center justify-between border-b-2 border-red-500 bg-red-600 px-4 py-2.5 text-xs font-bold text-white">
          <span>DELETE ALL {history.length} QUERIES?</span>
          <div className="flex items-center gap-1.5">
            <button
              type="button"
              onClick={handleConfirmClear}
              className="rounded-none border-2 border-white bg-black px-2 py-1 font-black uppercase text-white hover:bg-yellow-400 hover:text-black"
            >
              Confirm
            </button>
            <button
              type="button"
              onClick={() => setConfirmClearAll(false)}
              className="rounded-none border-2 border-black bg-white px-2 py-1 font-black uppercase text-black hover:bg-zinc-200"
            >
              Cancel
            </button>
          </div>
        </div>
      )}

      {/* History List */}
      <div className="flex-1 overflow-y-auto p-3">
        {history.length === 0 ? (
          <div className="flex flex-col items-center justify-center border-2 border-dashed border-zinc-700 px-4 py-12 text-center">
            <Clock className="mb-2.5 h-7 w-7 text-yellow-400" />
            <p className="text-xs font-bold uppercase tracking-wider text-white">
              No previous queries yet
            </p>
            <p className="mt-1 text-[11px] leading-relaxed text-zinc-400">
              Resolved domains are automatically saved to your browser&apos;s local storage.
            </p>
          </div>
        ) : (
          <ul className="space-y-2">
            {history.map((item) => {
              const isSelected = activeRecord?.id === item.id;
              const itemStatus = getStatusBadgeClasses(item.response?.status);
              const hopCount =
                item.response?.hops ??
                (Array.isArray(item.response?.requests) ? item.response.requests.length : 0);

              return (
                <li key={item.id}>
                  <div
                    role="button"
                    tabIndex={0}
                    onClick={() => onSelectHistory(item)}
                    onKeyDown={(e) => {
                      if (e.key === 'Enter' || e.key === ' ') {
                        e.preventDefault();
                        onSelectHistory(item);
                      }
                    }}
                    className={`group relative flex cursor-pointer flex-col gap-1.5 rounded-none border-2 p-2.5 transition-all ${
                      isSelected
                        ? 'border-yellow-400 bg-zinc-900 shadow-[3px_3px_0px_0px_#facc15]'
                        : 'border-zinc-700 bg-black hover:border-white hover:bg-zinc-950'
                    }`}
                  >
                    {/* Top row: sharp status square + domain + quick action buttons */}
                    <div className="flex items-center justify-between gap-2">
                      <div className="flex min-w-0 items-center gap-2">
                        <span
                          className={`h-2.5 w-2.5 shrink-0 rounded-none ${itemStatus.dot}`}
                          title={`Status: ${String(item.response?.status || 'unknown')}`}
                        />
                        <span className="truncate font-mono text-xs font-bold text-white">
                          {String(item.domain || '')}
                        </span>
                      </div>

                      <div className="flex shrink-0 items-center gap-1 opacity-100 transition-opacity sm:opacity-0 sm:group-hover:opacity-100">
                        <button
                          type="button"
                          onClick={(e) => {
                            e.stopPropagation();
                            onRerunQuery(item.domain);
                          }}
                          title="Re-run fresh query"
                          className="rounded-none border border-cyan-400 bg-black p-1 text-cyan-400 hover:bg-cyan-400 hover:text-black"
                        >
                          <RefreshCw className="h-3.5 w-3.5" />
                        </button>
                        <button
                          type="button"
                          onClick={(e) => {
                            e.stopPropagation();
                            onDeleteHistoryItem(item.id);
                          }}
                          title="Delete from history"
                          className="rounded-none border border-red-500 bg-black p-1 text-red-500 hover:bg-red-600 hover:text-white"
                        >
                          <Trash2 className="h-3.5 w-3.5" />
                        </button>
                      </div>
                    </div>

                    {/* Bottom row: IP, hops, relative time */}
                    <div className="flex items-center justify-between gap-2 pl-4 text-[11px]">
                      <span className="truncate font-mono font-bold text-cyan-400">
                        {String(item.response?.ip || 'NO IP')}
                      </span>
                      <div className="flex shrink-0 items-center gap-1.5 font-mono text-zinc-300">
                        <span className="font-bold text-yellow-400">{hopCount}H</span>
                        <span>/</span>
                        <span>{formatRelativeTime(item.timestamp, nowTick)}</span>
                      </div>
                    </div>
                  </div>
                </li>
              );
            })}
          </ul>
        )}
      </div>

      {/* Sidebar Footer */}
      <div className="border-t-2 border-white bg-zinc-950 px-4 py-2.5 text-[11px] font-bold uppercase tracking-wider text-zinc-300">
        Stored in <code className="font-mono text-yellow-400">localStorage</code>
      </div>
    </div>
  );

  return (
    <>
      {/* Desktop Persistent Sidebar */}
      <aside className="hidden w-72 shrink-0 border-r-2 border-white lg:block xl:w-80">
        {sidebarContent}
      </aside>

      {/* Mobile Drawer Sidebar */}
      {mobileOpen && (
        <div className="fixed inset-0 z-40 flex lg:hidden">
          <div
            className="fixed inset-0 bg-black/80"
            onClick={onCloseMobile}
          />
          <div className="relative z-50 w-80 max-w-[85vw] border-r-2 border-white">
            {sidebarContent}
          </div>
        </div>
      )}
    </>
  );
}
