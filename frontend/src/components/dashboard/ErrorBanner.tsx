import type { ErrorState } from '../../types/dns';
import { AlertCircle, Sparkles } from '../common/Icons';

export interface ErrorBannerProps {
  error: ErrorState;
  onTrySample: (domain: string) => void;
}

export function ErrorBanner({ error, onTrySample }: ErrorBannerProps) {
  return (
    <div className="mb-6 rounded-none border-2 border-red-500 bg-red-600 p-4 text-white shadow-[4px_4px_0px_0px_#ffffff]">
      <div className="flex flex-col gap-3 sm:flex-row sm:items-start sm:justify-between">
        <div className="flex items-start gap-3">
          <AlertCircle className="mt-0.5 h-5 w-5 shrink-0 text-white" />
          <div className="space-y-1">
            <p className="text-sm font-black uppercase tracking-wide text-white">
              {error.rateLimited ? 'Rate limit exceeded — request blocked' : error.message}
            </p>
            {error.detail && (
              <p className="font-mono text-xs font-bold text-yellow-200">
                {error.detail}
              </p>
            )}
          </div>
        </div>

        {error.canTrySample && (
          <button
            type="button"
            onClick={() => onTrySample(error.failedDomain || 'github.com')}
            className="inline-flex shrink-0 items-center justify-center gap-1.5 rounded-none border-2 border-black bg-yellow-400 px-3 py-2 text-xs font-black uppercase tracking-wider text-black transition-colors hover:bg-white"
          >
            <Sparkles className="h-3.5 w-3.5" />
            <span>Try Sample Data</span>
          </button>
        )}
      </div>
    </div>
  );
}
