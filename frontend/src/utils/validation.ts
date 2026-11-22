import type { DomainValidationResult } from '../types/dns';

/**
 * Cleans protocol prefixes, paths, and whitespace, then validates domain syntax.
 */
export function sanitizeAndValidateDomain(raw: string): DomainValidationResult {
  const cleaned = String(raw || '')
    .trim()
    .toLowerCase()
    .replace(/^https?:\/\//, '')
    .replace(/\/.*$/, '')
    .replace(/\.$/, '');

  if (!cleaned) {
    return { valid: false, error: 'Please enter a domain name to resolve.' };
  }

  const domainRegex = /^(?!-)[a-z0-9-]{1,63}(?<!-)(\.(?!-)[a-z0-9-]{1,63}(?<!-))+$/;
  if (!domainRegex.test(cleaned)) {
    return {
      valid: false,
      error: `"${cleaned}" does not look like a valid domain name (e.g. github.com).`,
    };
  }

  return { valid: true, domain: cleaned };
}

/**
 * Constructs the resolver query URL with `?domain=...` (default `./?domain=...`).
 */
export function buildQueryUrl(endpoint: string, domain: string): string {
  const base = String(endpoint || './').trim() || './';
  const separator = base.includes('?') ? '&' : '?';
  return `${base}${separator}domain=${encodeURIComponent(domain)}`;
}
