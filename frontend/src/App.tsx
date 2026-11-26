import { useState, useEffect, useRef, type FormEvent } from 'react';
import type { DnsResponse, ErrorState, QueryRecord } from './types/dns';
import {
  ENDPOINT_STORAGE_KEY,
  MAX_HISTORY_ITEMS,
  STORAGE_KEY,
} from './constants/dns';
import { loadFromStorage, saveToStorage } from './utils/storage';
import { buildQueryUrl, sanitizeAndValidateDomain } from './utils/validation';
import { buildMockResponse } from './utils/mockData';
import { Header } from './components/dashboard/Header';
import { HistorySidebar } from './components/dashboard/HistorySidebar';
import { SearchSection } from './components/dashboard/SearchSection';
import { ErrorBanner } from './components/dashboard/ErrorBanner';
import { LoadingSkeleton } from './components/dashboard/LoadingSkeleton';
import { ResultSection } from './components/dashboard/ResultSection';

export default function App() {
  // Core query & result state
  const [queryInput, setQueryInput] = useState('');
  const [activeRecord, setActiveRecord] = useState<QueryRecord | null>(null);
  const [isLoading, setIsLoading] = useState(false);
  const [errorState, setErrorState] = useState<ErrorState | null>(null);

  // Configuration state
  const [endpoint, setEndpoint] = useState<string>(() =>
    loadFromStorage(ENDPOINT_STORAGE_KEY, 'http://localhost:3000/resolve')
  );
  const [demoMode, setDemoMode] = useState(false);

  // History state persisted in localStorage
  const [history, setHistory] = useState<QueryRecord[]>(() => {
    const saved = loadFromStorage(STORAGE_KEY, []);
    return Array.isArray(saved) ? saved : [];
  });

  // Responsive sidebar state
  const [mobileSidebarOpen, setMobileSidebarOpen] = useState(false);

  // Periodic tick to keep relative timestamps fresh
  const [nowTick, setNowTick] = useState<number>(() => Date.now());
  const inputRef = useRef<HTMLInputElement>(null);

  useEffect(() => {
    const interval = setInterval(() => setNowTick(Date.now()), 30000);
    return () => clearInterval(interval);
  }, []);

  // Sync history to localStorage whenever it changes
  useEffect(() => {
    saveToStorage(STORAGE_KEY, history);
  }, [history]);

  // Sync custom endpoint to localStorage
  useEffect(() => {
    saveToStorage(ENDPOINT_STORAGE_KEY, endpoint);
  }, [endpoint]);

  /**
   * Executes a DNS lookup either against the configured backend (`./?domain=...`)
   * or using built-in mock data when Demo Mode is enabled.
   */
  const executeQuery = async (
    rawDomain: string,
    { forceDemo = false }: { forceDemo?: boolean } = {}
  ) => {
    const validation = sanitizeAndValidateDomain(rawDomain);
    if (!validation.valid || !validation.domain) {
      setErrorState({
        message: validation.error || 'Invalid domain',
        detail: null,
        canTrySample: false,
        failedDomain: null,
      });
      return;
    }

    const domain = validation.domain;
    setQueryInput(domain);
    setErrorState(null);
    setIsLoading(true);
    setMobileSidebarOpen(false);

    const useDemo = forceDemo || demoMode;
    const startTime = performance.now();

    try {
      let data: DnsResponse;

      if (useDemo) {
        await new Promise((resolve) => setTimeout(resolve, 320));
        data = buildMockResponse(domain);
      } else {
        const url = buildQueryUrl(endpoint, domain);
        const controller = new AbortController();
        const timeoutId = setTimeout(() => controller.abort(), 15000);

        let response: Response;
        try {
          response = await fetch(url, {
            method: 'GET',
            headers: { Accept: 'application/json' },
            signal: controller.signal,
          });
        } finally {
          clearTimeout(timeoutId);
        }

        if (!response.ok) {
          throw new Error(`HTTP ${response.status} ${response.statusText || 'Error'}`);
        }

        const rawText = await response.text();
        let payload: unknown;
        try {
          payload = JSON.parse(rawText);
        } catch {
          if (response.ok) {
            throw new Error(
              'Proxy returned non-JSON content. Ensure the Express DNS proxy is listening on the configured endpoint.'
            );
          }
          payload = rawText;
        }

        if (!response.ok) {
          const responseError =
            typeof payload === 'object' &&
            payload !== null &&
            'error' in payload &&
            typeof payload.error === 'string'
              ? payload.error
              : typeof payload === 'string' && payload.trim()
                ? payload.trim()
                : `HTTP ${response.status} ${response.statusText || 'Error'}`;

          if (response.status === 429) {
            setErrorState({
              message: 'Request blocked by rate limiter (HTTP 429)',
              detail: responseError,
              canTrySample: false,
              failedDomain: domain,
              rateLimited: true,
            });
            return;
          }

          throw new Error(responseError);
        }

        if (!payload || typeof payload !== 'object') {
          throw new Error('Unexpected empty or invalid JSON payload from proxy.');
        }

        if (!('cacheHit' in payload) || typeof payload.cacheHit !== 'boolean') {
          throw new Error('Proxy response is missing the required boolean "cacheHit" field.');
        }

        data = payload as DnsResponse;
      }

      const latencyMs = Math.max(1, Math.round(performance.now() - startTime));

      const record: QueryRecord = {
        id: `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`,
        domain: String(data.domain || domain),
        timestamp: Date.now(),
        latencyMs,
        source: useDemo ? 'demo' : 'live',
        response: data,
      };

      setActiveRecord(record);
      setHistory((prev) => [record, ...prev].slice(0, MAX_HISTORY_ITEMS));
    } catch (err: unknown) {
      const isAbort = err instanceof DOMException && err.name === 'AbortError';
      const targetUrl = buildQueryUrl(endpoint, domain);
      const errorMessage =
        err instanceof Error ? err.message : 'Network error or CORS restriction.';

      setErrorState({
        message: isAbort
          ? 'Request timed out after 15 seconds.'
          : `Failed to query DNS proxy at ${targetUrl}`,
        detail: errorMessage,
        canTrySample: !useDemo,
        failedDomain: domain,
      });
    } finally {
      setIsLoading(false);
    }
  };

  const handleFormSubmit = (e: FormEvent) => {
    e.preventDefault();
    executeQuery(queryInput);
  };

  const handleSelectHistory = (item: QueryRecord) => {
    setErrorState(null);
    setQueryInput(item.domain);
    setActiveRecord({ ...item, loadedFromHistory: true });
    setMobileSidebarOpen(false);
  };

  const handleDeleteHistoryItem = (id: string) => {
    setHistory((prev) => prev.filter((item) => item.id !== id));
    if (activeRecord?.id === id) {
      setActiveRecord(null);
    }
  };

  const handleClearAllHistory = () => {
    setHistory([]);
  };

  const handleResetToHome = () => {
    setActiveRecord(null);
    setErrorState(null);
    setQueryInput('');
    setTimeout(() => inputRef.current?.focus(), 50);
  };

  const hasWorkspaceContent = Boolean(activeRecord || isLoading || errorState);

  return (
    <div className="flex h-screen w-full flex-col overflow-hidden bg-black text-white selection:bg-yellow-400 selection:text-black">
      {/* Top Navigation & Configuration Bar */}
      <Header
        demoMode={demoMode}
        onToggleDemoMode={() => setDemoMode((prev) => !prev)}
        onOpenMobileSidebar={() => setMobileSidebarOpen(true)}
        onResetToHome={handleResetToHome}
      />

      {/* Main Body: Collapsible History Sidebar + Workspace */}
      <div className="relative flex flex-1 overflow-hidden">
        {/* Sidebar (Desktop and Mobile Drawer) */}
        <HistorySidebar
          history={history}
          activeRecord={activeRecord}
          nowTick={nowTick}
          mobileOpen={mobileSidebarOpen}
          onCloseMobile={() => setMobileSidebarOpen(false)}
          onSelectHistory={handleSelectHistory}
          onDeleteHistoryItem={handleDeleteHistoryItem}
          onClearAllHistory={handleClearAllHistory}
          onRerunQuery={(domain) => executeQuery(domain)}
        />

        {/* Primary Workspace */}
        <main className="relative flex-1 overflow-y-auto bg-black">
          <div
            className={`mx-auto flex min-h-full w-full max-w-4xl flex-col px-4 py-6 sm:px-6 lg:px-8 ${
              hasWorkspaceContent ? 'justify-start' : 'justify-center pb-20'
            }`}
          >
            {/* Search Hero / Anchored Search Bar */}
            <SearchSection
              queryInput={queryInput}
              onQueryInputChange={setQueryInput}
              isLoading={isLoading}
              hasWorkspaceContent={hasWorkspaceContent}
              endpoint={endpoint}
              onSubmit={handleFormSubmit}
              onSelectDomain={(domain) => executeQuery(domain)}
              inputRef={inputRef}
            />

            {/* Error Banner */}
            {errorState && (
              <ErrorBanner
                error={errorState}
                onTrySample={(domain) => executeQuery(domain, { forceDemo: true })}
              />
            )}

            {/* Loading Skeleton */}
            {isLoading && <LoadingSkeleton />}

            {/* Active DNS Resolution Result */}
            {!isLoading && activeRecord && activeRecord.response && (
              <ResultSection
                activeRecord={activeRecord}
                nowTick={nowTick}
                onRerunQuery={(domain) => executeQuery(domain)}
              />
            )}
          </div>
        </main>
      </div>
    </div>
  );
}
