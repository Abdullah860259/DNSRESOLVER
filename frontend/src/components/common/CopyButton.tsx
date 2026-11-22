import { useState, type MouseEvent } from 'react';
import { Check, Copy } from './Icons';

export interface CopyButtonProps {
  text: string;
  label?: string;
  className?: string;
}

/**
 * Reusable copy-to-clipboard button with crisp high-contrast feedback.
 */
export function CopyButton({ text, label, className = '' }: CopyButtonProps) {
  const [copied, setCopied] = useState(false);

  const handleCopy = async (e: MouseEvent<HTMLButtonElement>) => {
    e.stopPropagation();
    if (!text) return;
    try {
      await navigator.clipboard.writeText(String(text));
      setCopied(true);
      setTimeout(() => setCopied(false), 1800);
    } catch {
      const textarea = document.createElement('textarea');
      textarea.value = String(text);
      textarea.style.position = 'fixed';
      textarea.style.opacity = '0';
      document.body.appendChild(textarea);
      textarea.select();
      try {
        document.execCommand('copy');
        setCopied(true);
        setTimeout(() => setCopied(false), 1800);
      } catch (err) {
        console.error('Copy failed:', err);
      }
      document.body.removeChild(textarea);
    }
  };

  return (
    <button
      type="button"
      onClick={handleCopy}
      title={copied ? 'Copied!' : label || 'Copy to clipboard'}
      className={`inline-flex items-center gap-1.5 rounded-none border-2 px-2 py-1 text-xs font-bold uppercase tracking-wider transition-colors ${
        copied
          ? 'border-lime-400 bg-lime-400 text-black'
          : 'border-white bg-black text-white hover:border-yellow-400 hover:bg-yellow-400 hover:text-black'
      } ${className}`}
    >
      {copied ? (
        <>
          <Check className="h-3.5 w-3.5" />
          <span>Copied</span>
        </>
      ) : (
        <>
          <Copy className="h-3.5 w-3.5" />
          {label && <span>{label}</span>}
        </>
      )}
    </button>
  );
}
