import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { Chess, type Square } from "chess.js";
import { Chessboard } from "react-chessboard";
import type { Arrow, Piece, Square as BoardSquare } from "react-chessboard/dist/chessboard/types";

import { api, type Analysis, type EngineMove } from "../api";
import { EvalBar } from "../components/EvalBar";
import { MoveList } from "../components/MoveList";
import { PlayerStrip } from "../components/PlayerStrip";
import { formatScore } from "../lib/score";
import { useElementWidth } from "../lib/useElementWidth";

type Color = "w" | "b";
type Status = "setup" | "playing" | "over";
type ThinkMode = "clock" | 1000 | 3000;

const START_MS = 10 * 60 * 1000; // rapid 10+0
const HINT_COLOR = "rgba(34, 197, 94, 0.85)";

interface GameResult {
  result: "1-0" | "0-1" | "½-½";
  reason: string;
}

// The game is stored as a list of UCI moves; the chess.js object is derived
// from it. Replaying ~100 moves is microseconds, and it makes takeback and
// "new game" trivial: just change the list.
function replay(moves: string[]): Chess {
  const g = new Chess();
  for (const m of moves) g.move({ from: m.slice(0, 2), to: m.slice(2, 4), promotion: m[4] });
  return g;
}

function detectGameOver(g: Chess): GameResult | null {
  if (g.isCheckmate()) return { result: g.turn() === "w" ? "0-1" : "1-0", reason: "checkmate" };
  if (g.isStalemate()) return { result: "½-½", reason: "stalemate" };
  if (g.isThreefoldRepetition()) return { result: "½-½", reason: "threefold repetition" };
  if (g.isInsufficientMaterial()) return { result: "½-½", reason: "insufficient material" };
  if (g.isDrawByFiftyMoves()) return { result: "½-½", reason: "50-move rule" };
  return null;
}

function kingSquare(g: Chess, color: Color): Square | null {
  for (const row of g.board()) for (const p of row) if (p && p.type === "k" && p.color === color) return p.square;
  return null;
}

export function PlayPage({ engineName }: { engineName: string }) {
  // ---------------------------------------------------------------- state
  const [status, setStatus] = useState<Status>("setup");
  const [player, setPlayer] = useState<Color>("w");
  const [orientation, setOrientation] = useState<"white" | "black">("white");
  const [moves, setMoves] = useState<string[]>([]);
  const [clocks, setClocks] = useState({ w: START_MS, b: START_MS });
  const [result, setResult] = useState<GameResult | null>(null);
  const [thinking, setThinking] = useState(false);
  const [lastEngine, setLastEngine] = useState<EngineMove | null>(null);
  const [analysis, setAnalysis] = useState<(Analysis & { fen: string }) | null>(null);
  const [showEval, setShowEval] = useState(true);
  const [showHint, setShowHint] = useState(false);
  const [thinkMode, setThinkMode] = useState<ThinkMode>("clock");
  const [selected, setSelected] = useState<Square | null>(null);
  const [error, setError] = useState<string | null>(null);
  const [boardRef, boardWidth] = useElementWidth<HTMLDivElement>();

  const game = useMemo(() => replay(moves), [moves]);
  const fen = game.fen();
  const turn = game.turn() as Color;
  const history = useMemo(() => game.history({ verbose: true }), [game]);
  const lastMove = history[history.length - 1];

  // Refs for values read inside async callbacks / intervals.
  const clocksRef = useRef(clocks);
  clocksRef.current = clocks;
  const gameId = useRef(0); // bumped on new game / takeback / resign: stale engine replies are ignored
  const requestedPly = useRef(-1); // guards against requesting the same engine move twice

  // ---------------------------------------------------------------- game control
  const startGame = (color: Color | "random") => {
    const c: Color = color === "random" ? (Math.random() < 0.5 ? "w" : "b") : color;
    gameId.current++;
    requestedPly.current = -1;
    setPlayer(c);
    setOrientation(c === "w" ? "white" : "black");
    setMoves([]);
    setClocks({ w: START_MS, b: START_MS });
    setResult(null);
    setLastEngine(null);
    setAnalysis(null);
    setSelected(null);
    setThinking(false);
    setError(null);
    setStatus("playing");
  };

  const finish = useCallback((r: GameResult) => {
    gameId.current++;
    setThinking(false);
    setResult(r);
    setStatus("over");
  }, []);

  const resign = () => finish({ result: player === "w" ? "0-1" : "1-0", reason: "resignation" });

  const takeback = () => {
    if (status !== "playing" || thinking || moves.length === 0) return;
    gameId.current++;
    requestedPly.current = -1;
    // Undo until it's the player's move again (1 ply if the engine hasn't replied, else 2).
    let m = moves.slice(0, -1);
    if (replay(m).turn() !== player) m = m.slice(0, -1);
    setMoves(m);
    setSelected(null);
  };

  // ---------------------------------------------------------------- end-of-game detection
  useEffect(() => {
    if (status !== "playing") return;
    const over = detectGameOver(game);
    if (over) finish(over);
  }, [game, status, finish]);

  // ---------------------------------------------------------------- clocks
  useEffect(() => {
    if (status !== "playing") return;
    let last = performance.now();
    const tick = () => {
      const now = performance.now();
      const dt = now - last;
      last = now;
      setClocks((c) => ({ ...c, [turn]: Math.max(0, c[turn] - dt) }));
    };
    const id = setInterval(tick, 100);
    return () => {
      clearInterval(id);
      tick(); // charge the time since the last tick to the side that just moved
    };
  }, [status, turn]);

  useEffect(() => {
    if (status === "playing" && clocks[turn] <= 0) {
      finish({ result: turn === "w" ? "0-1" : "1-0", reason: "timeout" });
    }
  }, [clocks, turn, status, finish]);

  // ---------------------------------------------------------------- engine's move
  useEffect(() => {
    if (status !== "playing" || turn === player || game.isGameOver()) return;
    if (requestedPly.current === moves.length) return;
    requestedPly.current = moves.length;

    const id = gameId.current;
    const c = clocksRef.current;
    const req =
      thinkMode === "clock"
        ? { moves, wtime: Math.round(c.w), btime: Math.round(c.b), winc: 0, binc: 0 }
        : { moves, movetime: thinkMode };
    setThinking(true);
    api
      .move(req)
      .then((r) => {
        if (id !== gameId.current) return;
        setLastEngine(r);
        setMoves((m) => [...m, r.uci]);
      })
      .catch((e: Error) => id === gameId.current && setError(e.message))
      .finally(() => id === gameId.current && setThinking(false));
  }, [status, turn, player, moves, game, thinkMode]);

  // ---------------------------------------------------------------- eval bar + hint
  useEffect(() => {
    if (status === "setup" || !(showEval || showHint) || game.isGameOver()) return;
    const ctrl = new AbortController();
    const t = setTimeout(() => {
      api
        .analyse({ moves, movetime: 400 }, ctrl.signal)
        .then((a) => setAnalysis({ ...a, fen }))
        .catch(() => {});
    }, 150); // debounce: don't analyse positions we click through quickly
    return () => {
      clearTimeout(t);
      ctrl.abort();
    };
  }, [fen, moves, status, showEval, showHint, game]);

  const currentAnalysis = analysis && analysis.fen === fen ? analysis : null;

  // ---------------------------------------------------------------- moving pieces
  const canMove = status === "playing" && turn === player && !thinking;

  const tryMove = (from: Square, to: Square, promotion?: string): boolean => {
    if (!canMove) return false;
    const g = new Chess(fen);
    try {
      const m = g.move({ from, to, promotion: promotion ?? "q" });
      setMoves((ms) => [...ms, m.from + m.to + (m.promotion ?? "")]);
      setSelected(null);
      return true;
    } catch {
      return false;
    }
  };

  const onPieceDrop = (from: BoardSquare, to: BoardSquare, piece: Piece): boolean => {
    // After the promotion dialog, `piece` is the piece chosen (e.g. "wN").
    const moving = game.get(from as Square);
    const promotion = moving?.type === "p" && piece[1] !== "P" ? piece[1].toLowerCase() : undefined;
    return tryMove(from as Square, to as Square, promotion);
  };

  const legalTargets = useMemo(
    () => (selected ? game.moves({ square: selected, verbose: true }) : []),
    [game, selected],
  );

  const onSquareClick = (sq: BoardSquare) => {
    const square = sq as Square;
    if (selected && legalTargets.some((m) => m.to === square)) {
      tryMove(selected, square); // click-to-move promotes to a queen
      return;
    }
    const p = game.get(square);
    setSelected(p && p.color === player && canMove ? square : null);
  };

  // ---------------------------------------------------------------- board decorations
  const squareStyles = useMemo(() => {
    const s: Record<string, React.CSSProperties> = {};
    if (lastMove) {
      s[lastMove.from] = { background: "rgba(250, 204, 21, 0.42)" };
      s[lastMove.to] = { background: "rgba(250, 204, 21, 0.42)" };
    }
    if (game.inCheck()) {
      const k = kingSquare(game, turn);
      if (k) s[k] = { background: "radial-gradient(circle, rgba(239,68,68,0.9) 0%, rgba(239,68,68,0.35) 45%, transparent 75%)" };
    }
    if (selected) s[selected] = { ...s[selected], background: "rgba(56, 189, 248, 0.5)" };
    for (const m of legalTargets) {
      s[m.to] = {
        ...s[m.to],
        background: m.captured
          ? "radial-gradient(circle, transparent 58%, rgba(15,23,42,0.35) 60%)"
          : "radial-gradient(circle, rgba(15,23,42,0.32) 22%, transparent 24%)",
      };
    }
    return s;
  }, [lastMove, game, turn, selected, legalTargets]);

  const arrows: Arrow[] = useMemo(() => {
    if (!showHint || !canMove || !currentAnalysis?.best) return [];
    const b = currentAnalysis.best;
    return [[b.slice(0, 2) as BoardSquare, b.slice(2, 4) as BoardSquare, HINT_COLOR]];
  }, [showHint, canMove, currentAnalysis]);

  // ---------------------------------------------------------------- render
  const engineColor: Color = player === "w" ? "b" : "w";
  const topColor: Color = orientation === "white" ? "b" : "w";
  const strip = (color: Color) =>
    color === player ? (
      <PlayerStrip name="You" color={color} ms={clocks[color]} active={status === "playing" && turn === color} />
    ) : (
      <PlayerStrip
        name={engineName}
        subtitle={lastEngine ? `depth ${lastEngine.depth} · ${formatScore(lastEngine.score)}` : undefined}
        color={color}
        ms={clocks[color]}
        active={status === "playing" && turn === color}
        thinking={thinking}
      />
    );

  return (
    <div className="play">
      <EvalBar
        score={currentAnalysis?.score ?? null}
        result={result?.result}
        orientation={orientation}
        hidden={!showEval}
      />

      <div className="board-col">
        {strip(topColor)}
        <div className="board-wrap" ref={boardRef}>
          <Chessboard
            id="play"
            boardWidth={boardWidth || undefined}
            position={fen}
            boardOrientation={orientation}
            onPieceDrop={onPieceDrop}
            onSquareClick={onSquareClick}
            isDraggablePiece={({ piece }) => canMove && piece[0] === player}
            customSquareStyles={squareStyles}
            customArrows={arrows}
            areArrowsAllowed
            customArrowColor="rgba(249, 115, 22, 0.85)"
            customDarkSquareStyle={{ backgroundColor: "#6f8aa6" }}
            customLightSquareStyle={{ backgroundColor: "#dde4ec" }}
            customBoardStyle={{ borderRadius: "6px", boxShadow: "0 10px 30px rgba(0,0,0,0.35)" }}
            animationDuration={150}
          />
          {status === "over" && result && (
            <div className="result-banner">
              <div className="result-banner__score">{result.result}</div>
              <div className="result-banner__reason">{result.reason}</div>
            </div>
          )}
        </div>
        {strip(topColor === "w" ? "b" : "w")}
      </div>

      <aside className="panel">
        {status === "setup" ? (
          <section className="card">
            <h2>New game · Rapid 10+0</h2>
            <p className="muted">Play against {engineName}. Right-click and drag to draw arrows.</p>
            <ThinkSelect value={thinkMode} onChange={setThinkMode} />
            <div className="btn-row">
              <button className="btn" onClick={() => startGame("w")}>Play White</button>
              <button className="btn" onClick={() => startGame("b")}>Play Black</button>
              <button className="btn btn--ghost" onClick={() => startGame("random")}>Random</button>
            </div>
          </section>
        ) : (
          <>
            <section className="card">
              <div className="toggles">
                <label><input type="checkbox" checked={showEval} onChange={(e) => setShowEval(e.target.checked)} /> Eval bar</label>
                <label><input type="checkbox" checked={showHint} onChange={(e) => setShowHint(e.target.checked)} /> Best-move hint</label>
              </div>
              {showHint && currentAnalysis?.best_san && canMove && (
                <p className="hint">
                  Engine suggests <strong>{currentAnalysis.best_san}</strong> ({formatScore(currentAnalysis.score)}, depth{" "}
                  {currentAnalysis.depth})
                </p>
              )}
            </section>

            <section className="card card--grow">
              <MoveList sans={history.map((m) => m.san)} />
            </section>

            <section className="card">
              <div className="btn-row">
                {status === "playing" ? (
                  <>
                    <button className="btn btn--ghost" onClick={takeback} disabled={thinking || moves.length === 0}>Takeback</button>
                    <button className="btn btn--ghost" onClick={() => setOrientation((o) => (o === "white" ? "black" : "white"))}>Flip</button>
                    <button className="btn btn--danger" onClick={resign}>Resign</button>
                  </>
                ) : (
                  <>
                    <button className="btn" onClick={() => setStatus("setup")}>New game</button>
                    <button className="btn btn--ghost" onClick={() => setOrientation((o) => (o === "white" ? "black" : "white"))}>Flip</button>
                  </>
                )}
              </div>
              {error && <p className="error">{error}</p>}
              <p className="muted small">
                You play {player === "w" ? "White" : "Black"} · engine plays {engineColor === "w" ? "White" : "Black"}
              </p>
            </section>
          </>
        )}
      </aside>
    </div>
  );
}

function ThinkSelect({ value, onChange }: { value: ThinkMode; onChange: (v: ThinkMode) => void }) {
  return (
    <label className="field">
      <span>Engine thinking time</span>
      <select
        value={String(value)}
        onChange={(e) => onChange(e.target.value === "clock" ? "clock" : (Number(e.target.value) as ThinkMode))}
      >
        <option value="clock">Use its clock (full strength)</option>
        <option value="3000">3 s per move</option>
        <option value="1000">1 s per move</option>
      </select>
    </label>
  );
}
