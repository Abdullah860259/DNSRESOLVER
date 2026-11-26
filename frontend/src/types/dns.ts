export type ServerType = 'root' | 'tld' | 'authoritative' | string;
export type HopResult = 'referral' | 'answered' | 'resolved' | 'cname' | string;

export interface DnsHop {
  hop: number;
  domain: string;
  server_ip: string;
  server_type: ServerType;
  result: HopResult;
}

export interface DnsResponse {
  domain: string;
  ip: string;
  hops: number;
  status: string;
  cacheHit: boolean;
  requests: DnsHop[];
}
export interface QueryRecord {

  id: string;
  domain: string;
  timestamp: number;
  latencyMs: number;
  source: 'demo' | 'live';
  response: DnsResponse;
  loadedFromHistory?: boolean;
}

export interface ErrorState {
  message: string;
  detail: string | null;
  canTrySample: boolean;
  failedDomain: string | null;
  rateLimited?: boolean;
}

export interface DomainValidationResult {
  valid: boolean;
  domain?: string;
  error?: string;
}
