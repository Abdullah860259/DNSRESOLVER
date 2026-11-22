import { useState } from 'react';
import { Menu, Network, Settings, Sparkles, X } from '../common/Icons';

export interface HeaderProps {
  endpoint: string;
  onEndpointChange: (endpoint: string) => void;
  demoMode: boolean;
  onToggleDemoMode: () => void;
  onOpenMobileSidebar: () => void;
  onResetToHome: () => void;
}

export function Header({
  endpoint,
  onEndpointChange,
  demoMode,
  onToggleDemoMode,
  onOpenMobileSidebar,
  onResetToHome,
}: HeaderProps) {
  const [showEndpointInput, setShowEndpointInput] = useState(false);

  return (
    <header className="z-30 flex shrink-0 items-center justify-between gap-3 border-b-2 border-white bg-black px-3 py-2.5 sm:px-5">
      {/* Left: Mobile Sidebar Toggle + Brand */}
      <div className="flex items-center gap-2.5">
        <button
          type="button"
          onClick={onOpenMobileSidebar}
          className="inline-flex items-center justify-center rounded-none border-2 border-white bg-black p-2 text-white hover:bg-yellow-400 hover:text-black lg:hidden"
          aria-label="Open query history"
        >
          <Menu className="h-4 w-4" />
        </button>

        <button
          type="button"
          onClick={onResetToHome}
          className="flex items-center gap-2.5 text-left transition-opacity hover:opacity-90"
        >
          <div className="flex h-9 w-9 items-center justify-center rounded-none border-2 border-yellow-400 bg-yellow-400 text-black">
            <Network className="h-5 w-5" />
          </div>
          <div>
            <h1 className="font-mono text-base font-black uppercase tracking-wider text-white">
              DNS<span className="text-yellow-400">TRACE</span>
            </h1>
            <p className="hidden font-mono text-[10px] font-bold uppercase tracking-widest text-cyan-400 sm:block">
              Recursive Resolver Inspector
            </p>
          </div>
        </button>
      </div>

      {/* Right: Endpoint Config & Demo Mode Toggle */}
      <div className="flex items-center gap-2 sm:gap-3">
        {/* Configurable Endpoint Control */}
        <div className="relative flex items-center">
          {showEndpointInput ? (
            <div className="flex items-center gap-1.5 rounded-none border-2 border-cyan-400 bg-black px-2.5 py-1">
              <span className="text-[11px] font-black uppercase text-cyan-400">API:</span>
              <input
                type="text"
                value={endpoint}
                onChange={(e) => onEndpointChange(e.target.value)}
                placeholder="./"
                className="w-28 bg-transparent font-mono text-xs font-bold text-white focus:outline-none sm:w-44"
                aria-label="Backend endpoint URL"
              />
              <button
                type="button"
                onClick={() => setShowEndpointInput(false)}
                className="rounded-none p-0.5 text-white hover:bg-white hover:text-black"
                title="Close endpoint editor"
              >
                <X className="h-3.5 w-3.5" />
              </button>
            </div>
          ) : (
            <button
              type="button"
              onClick={() => setShowEndpointInput(true)}
              className="inline-flex items-center gap-1.5 rounded-none border-2 border-white bg-black px-2.5 py-1.5 text-xs font-bold text-white transition-colors hover:border-cyan-400 hover:bg-cyan-400 hover:text-black"
              title="Configure backend resolver endpoint"
            >
              <Settings className="h-3.5 w-3.5" />
              <span className="hidden font-mono sm:inline">
                {endpoint || './'}?domain=
              </span>
              <span className="font-mono sm:hidden">API</span>
            </button>
          )}
        </div>

        {/* Demo Mode Toggle */}
        <button
          type="button"
          onClick={onToggleDemoMode}
          role="switch"
          aria-checked={demoMode}
          className={`inline-flex items-center gap-2 rounded-none border-2 px-2.5 py-1.5 text-xs font-black uppercase tracking-wider transition-colors ${
            demoMode
              ? 'border-yellow-400 bg-yellow-400 text-black'
              : 'border-white bg-black text-white hover:border-yellow-400 hover:text-yellow-400'
          }`}
          title="Toggle Demo Mode to test with realistic mock DNS traces"
        >
          <Sparkles className="h-3.5 w-3.5" />
          <span className="hidden sm:inline">Demo Mode</span>
          <span
            className={`inline-flex h-4 w-7 items-center rounded-none border p-0.5 ${
              demoMode ? 'border-black bg-black' : 'border-white bg-zinc-900'
            }`}
          >
            <span
              className={`h-2.5 w-2.5 rounded-none transition-transform ${
                demoMode ? 'translate-x-3 bg-yellow-400' : 'translate-x-0 bg-white'
              }`}
            />
          </span>
        </button>
      </div>
    </header>
  );
}
