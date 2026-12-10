import { formatClock } from "../lib/score";

interface Props {
  name: string;
  subtitle?: string;
  color: "w" | "b";
  ms: number;
  active: boolean;
  thinking?: boolean;
}

export function PlayerStrip({ name, subtitle, color, ms, active, thinking }: Props) {
  const low = ms < 30_000;
  return (
    <div className="player">
      <div className="player__id">
        <span className={`player__swatch player__swatch--${color}`} />
        <span className="player__name">{name}</span>
        {subtitle && <span className="player__sub">{subtitle}</span>}
        {thinking && <span className="player__thinking">thinking…</span>}
      </div>
      <div className={`clock ${active ? "clock--active" : ""} ${active && low ? "clock--low" : ""}`}>
        {formatClock(ms)}
      </div>
    </div>
  );
}
