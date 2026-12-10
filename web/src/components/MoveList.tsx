import { useEffect, useRef } from "react";

interface Props {
  sans: string[];
}

export function MoveList({ sans }: Props) {
  const end = useRef<HTMLDivElement>(null);
  useEffect(() => {
    end.current?.scrollIntoView({ block: "nearest" }); // braces: an effect must not return the Promise newer browsers give back
  }, [sans.length]);

  const rows: { n: number; w: string; b?: string }[] = [];
  for (let i = 0; i < sans.length; i += 2) rows.push({ n: i / 2 + 1, w: sans[i], b: sans[i + 1] });

  return (
    <div className="movelist">
      {rows.length === 0 && <div className="movelist__empty">No moves yet</div>}
      {rows.map((r, i) => {
        const lastRow = i === rows.length - 1;
        return (
          <div className="movelist__row" key={r.n}>
            <span className="movelist__n">{r.n}.</span>
            <span className={`movelist__m ${lastRow && !r.b ? "movelist__m--last" : ""}`}>{r.w}</span>
            <span className={`movelist__m ${lastRow && r.b ? "movelist__m--last" : ""}`}>{r.b ?? ""}</span>
          </div>
        );
      })}
      <div ref={end} />
    </div>
  );
}
