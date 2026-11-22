import type { FormEvent, RefObject } from 'react';
import { Activity, RefreshCw, Search, X } from '../common/Icons';
import { EXAMPLE_DOMAINS } from '../../constants/dns';

export interface SearchSectionProps {
  queryInput: string;
  onQueryInputChange: (val: string) => void;
  isLoading: boolean;
  hasWorkspaceContent: boolean;
  endpoint: string;
  onSubmit: (e: FormEvent) => void;
  onSelectDomain: (domain: string) => void;
  inputRef: RefObject<HTMLInputElement | null>;
}

export function SearchSection({
  queryInput,
  onQueryInputChange,
  isLoading,
  hasWorkspaceContent,
  endpoint,
  onSubmit,
  onSelectDomain,
  inputRef,
}: SearchSectionProps) {
  return (
    <section
      className={`w-full transition-all duration-300 ${
        hasWorkspaceContent ? 'mb-6' : 'mx-auto max-w-2xl text-center'
      }`}
    >
      {!hasWorkspaceContent && (
        <div className="mb-7 space-y-3">
          <div className="mx-auto inline-flex items-center gap-2 rounded-none border-2 border-cyan-400 bg-cyan-400 px-3 py-1 text-xs font-black uppercase tracking-widest text-black">
            <Activity className="h-3.5 w-3.5" />
            <span>Iterative DNS Resolution Trace</span>
          </div>
          <h2 className="font-mono text-2xl font-black uppercase tracking-tight text-white sm:text-4xl">
            Resolve &amp; Inspect Every Hop
          </h2>
          <p className="mx-auto max-w-lg text-sm font-medium text-zinc-300">
            Query your backend DNS resolver at{' '}
            <code className="rounded-none border border-yellow-400 bg-zinc-950 px-1.5 py-0.5 font-mono text-xs font-bold text-yellow-400">
              {endpoint || './'}?domain=...
            </code>{' '}
            and inspect root, TLD, and authoritative referrals in real time.
          </p>
        </div>
      )}

      {/* Search Input Form */}
      <form
        onSubmit={onSubmit}
        className={`relative mx-auto w-full ${hasWorkspaceContent ? 'max-w-4xl' : 'max-w-2xl'}`}
      >
        <div className="group relative flex items-center rounded-none border-2 border-white bg-zinc-950 p-1.5 shadow-[6px_6px_0px_0px_#facc15] transition-all focus-within:border-yellow-400">
          <Search className="ml-3 h-5 w-5 shrink-0 text-white transition-colors group-focus-within:text-yellow-400" />
          <input
            ref={inputRef}
            type="text"
            value={queryInput}
            onChange={(e) => onQueryInputChange(e.target.value)}
            placeholder="ENTER DOMAIN (E.G. GITHUB.COM)..."
            autoComplete="off"
            spellCheck={false}
            className="w-full bg-transparent px-3 py-2.5 font-mono text-sm font-bold text-white placeholder-zinc-500 focus:outline-none sm:text-base"
            aria-label="Domain name to resolve"
          />
          {queryInput && !isLoading && (
            <button
              type="button"
              onClick={() => {
                onQueryInputChange('');
                inputRef.current?.focus();
              }}
              className="mr-1 rounded-none border border-zinc-600 p-1.5 text-white hover:border-white hover:bg-white hover:text-black"
              aria-label="Clear search input"
            >
              <X className="h-4 w-4" />
            </button>
          )}
          <button
            type="submit"
            disabled={isLoading}
            className="inline-flex shrink-0 items-center gap-2 rounded-none border-2 border-yellow-400 bg-yellow-400 px-4 py-2.5 font-mono text-sm font-black uppercase tracking-wider text-black transition-colors hover:border-cyan-400 hover:bg-cyan-400 active:translate-x-[1px] active:translate-y-[1px] disabled:cursor-not-allowed disabled:opacity-60 sm:px-6"
          >
            {isLoading ? (
              <>
                <RefreshCw className="h-4 w-4 animate-spin" />
                <span>Resolving</span>
              </>
            ) : (
              <span>Resolve</span>
            )}
          </button>
        </div>

        {/* Quick-Try Example Chips */}
        <div
          className={`mt-4 flex flex-wrap items-center gap-2 text-xs ${
            hasWorkspaceContent ? 'justify-start' : 'justify-center'
          }`}
        >
          <span className="font-bold uppercase tracking-wider text-zinc-400">
            Quick try:
          </span>
          {EXAMPLE_DOMAINS.map((domain) => (
            <button
              key={domain}
              type="button"
              onClick={() => onSelectDomain(domain)}
              className="rounded-none border-2 border-zinc-600 bg-black px-2.5 py-1 font-mono text-xs font-bold text-white transition-colors hover:border-cyan-400 hover:bg-cyan-400 hover:text-black"
            >
              {domain}
            </button>
          ))}
        </div>
      </form>
    </section>
  );
}
