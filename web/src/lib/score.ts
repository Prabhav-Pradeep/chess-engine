import type { Score } from "../api";

/**
 * Centipawns -> White's winning chance in percent (0..100), using the
 * logistic curve Lichess fitted to real games. +1 pawn ~ 59%, +3 ~ 75%.
 * The eval bar uses this so that +0.5 and +1.0 look different but
 * +8 and +12 (both totally winning) look nearly the same.
 */
export function whiteWinPercent(score: Score | null | undefined): number {
  if (!score) return 50;
  if (score.mate !== undefined && score.mate !== null) {
    if (score.mate > 0) return 100;
    if (score.mate < 0) return 0;
    return 50;
  }
  const cp = Math.max(-2000, Math.min(2000, score.cp ?? 0));
  return 50 + 50 * (2 / (1 + Math.exp(-0.00368208 * cp)) - 1);
}

/** "+1.3", "-0.4", "M3", "-M2" */
export function formatScore(score: Score | null | undefined): string {
  if (!score) return "0.0";
  if (score.mate !== undefined && score.mate !== null) {
    return score.mate >= 0 ? `M${score.mate}` : `-M${-score.mate}`;
  }
  const p = (score.cp ?? 0) / 100;
  return (p > 0 ? "+" : "") + p.toFixed(1);
}

export function formatClock(ms: number): string {
  const total = Math.max(0, ms);
  const m = Math.floor(total / 60000);
  const s = Math.floor((total % 60000) / 1000);
  if (total < 20000) {
    const tenths = Math.floor((total % 1000) / 100);
    return `${m}:${String(s).padStart(2, "0")}.${tenths}`;
  }
  return `${m}:${String(s).padStart(2, "0")}`;
}
