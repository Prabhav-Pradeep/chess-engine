import type { Score } from "../api";
import { formatScore, whiteWinPercent } from "../lib/score";

interface Props {
  score: Score | null;
  /** Overrides the score once the game has ended: "1-0" | "0-1" | "½-½" */
  result?: string | null;
  orientation: "white" | "black";
  hidden?: boolean;
}

export function EvalBar({ score, result, orientation, hidden }: Props) {
  let white = whiteWinPercent(score);
  let label = formatScore(score);
  if (result === "1-0") [white, label] = [100, "1-0"];
  else if (result === "0-1") [white, label] = [0, "0-1"];
  else if (result) [white, label] = [50, "½-½"];

  const whiteAhead = white >= 50;
  // White fills from the bottom when viewing as White, from the top as Black.
  const fromBottom = orientation === "white";

  return (
    <div className={`evalbar ${hidden ? "evalbar--hidden" : ""}`} aria-label={`Evaluation ${label}`}>
      <div
        className="evalbar__white"
        style={{ height: `${white}%`, [fromBottom ? "bottom" : "top"]: 0 }}
      />
      {!hidden && (
        <span
          className={`evalbar__label ${whiteAhead ? "evalbar__label--on-white" : "evalbar__label--on-black"}`}
          style={whiteAhead === fromBottom ? { bottom: 4 } : { top: 4 }}
        >
          {label.replace("+", "")}
        </span>
      )}
    </div>
  );
}
