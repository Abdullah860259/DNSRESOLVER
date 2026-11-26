import type { DnsResponse } from '../types/dns';

/**
 * Builds realistic mock DNS resolver responses for Demo Mode.
 * Includes the exact 6-hop github.com trace schema.
 */
export function buildMockResponse(domain: string): DnsResponse {
  const lower = domain.toLowerCase();

  if (lower === 'github.com') {
    return {
      domain: 'github.com',
      ip: '4.186.157.192',
      hops: 6,
      status: 'success',
      cacheHit: false,
      requests: [
        {
          hop: 1,
          domain: 'github.com',
          server_ip: '198.97.190.53',
          server_type: 'root',
          result: 'referral',
        },
        {
          hop: 2,
          domain: 'github.com',
          server_ip: '192.5.6.30',
          server_type: 'authoritative',
          result: 'referral',
        },
        {
          hop: 3,
          domain: 'ns-520.awsdns-01.net',
          server_ip: '198.97.190.53',
          server_type: 'root',
          result: 'referral',
        },
        {
          hop: 4,
          domain: 'ns-520.awsdns-01.net',
          server_ip: '192.5.6.30',
          server_type: 'authoritative',
          result: 'referral',
        },
        {
          hop: 5,
          domain: 'ns-520.awsdns-01.net',
          server_ip: '205.251.193.194',
          server_type: 'authoritative',
          result: 'answered',
        },
        {
          hop: 6,
          domain: 'github.com',
          server_ip: '205.251.194.8',
          server_type: 'authoritative',
          result: 'answered',
        },
      ],
    };
  }

  if (lower === 'google.com') {
    return {
      domain: 'google.com',
      ip: '142.250.190.78',
      hops: 3,
      status: 'success',
      cacheHit: false,
      requests: [
        {
          hop: 1,
          domain: 'google.com',
          server_ip: '198.41.0.4',
          server_type: 'root',
          result: 'referral',
        },
        {
          hop: 2,
          domain: 'google.com',
          server_ip: '192.5.6.30',
          server_type: 'tld',
          result: 'referral',
        },
        {
          hop: 3,
          domain: 'google.com',
          server_ip: '216.239.32.10',
          server_type: 'authoritative',
          result: 'answered',
        },
      ],
    };
  }

  if (lower === 'cloudflare.com') {
    return {
      domain: 'cloudflare.com',
      ip: '104.16.132.229',
      hops: 3,
      status: 'success',
      cacheHit: false,
      requests: [
        {
          hop: 1,
          domain: 'cloudflare.com',
          server_ip: '199.9.14.201',
          server_type: 'root',
          result: 'referral',
        },
        {
          hop: 2,
          domain: 'cloudflare.com',
          server_ip: '192.5.6.30',
          server_type: 'tld',
          result: 'referral',
        },
        {
          hop: 3,
          domain: 'cloudflare.com',
          server_ip: '173.245.58.100',
          server_type: 'authoritative',
          result: 'answered',
        },
      ],
    };
  }

  return {
    domain: lower,
    ip: '93.184.216.34',
    hops: 4,
    status: 'success',
    cacheHit: false,
    requests: [
      {
        hop: 1,
        domain: lower,
        server_ip: '198.97.190.53',
        server_type: 'root',
        result: 'referral',
      },
      {
        hop: 2,
        domain: lower,
        server_ip: '199.19.56.1',
        server_type: 'tld',
        result: 'referral',
      },
      {
        hop: 3,
        domain: `ns1.${lower}`,
        server_ip: '198.97.190.53',
        server_type: 'root',
        result: 'referral',
      },
      {
        hop: 4,
        domain: lower,
        server_ip: '199.43.135.53',
        server_type: 'authoritative',
        result: 'answered',
      },
    ],
  };
}
