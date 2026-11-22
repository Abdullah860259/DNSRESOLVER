export interface StatusBadgeClasses {
  bg: string;
  dot: string;
  innerDot: string;
}

export function getStatusBadgeClasses(status?: string): StatusBadgeClasses {
  const s = String(status || '').toLowerCase();
  if (s === 'success' || s === 'ok') {
    return {
      bg: 'bg-lime-400 border-lime-400 text-black',
      dot: 'bg-lime-400',
      innerDot: 'bg-black',
    };
  }
  if (s === 'partial' || s === 'timeout' || s === 'pending') {
    return {
      bg: 'bg-yellow-400 border-yellow-400 text-black',
      dot: 'bg-yellow-400',
      innerDot: 'bg-black',
    };
  }
  return {
    bg: 'bg-red-600 border-red-600 text-white',
    dot: 'bg-red-500',
    innerDot: 'bg-white',
  };
}

export function getServerTypeBadgeClasses(serverType?: string): string {
  const type = String(serverType || '').toLowerCase();
  if (type === 'root') {
    return 'bg-fuchsia-500 text-black border-fuchsia-500';
  }
  if (type === 'tld') {
    return 'bg-blue-500 text-white border-blue-500';
  }
  if (type === 'authoritative') {
    return 'bg-cyan-400 text-black border-cyan-400';
  }
  return 'bg-zinc-800 text-white border-white';
}

export function getResultBadgeClasses(result?: string): string {
  const res = String(result || '').toLowerCase();
  if (res === 'answered' || res === 'resolved') {
    return 'bg-lime-400 text-black border-lime-400';
  }
  if (res === 'referral' || res === 'cname') {
    return 'bg-yellow-400 text-black border-yellow-400';
  }
  return 'bg-red-600 text-white border-red-600';
}
