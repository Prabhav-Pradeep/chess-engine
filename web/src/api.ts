// Thin client for the FastAPI server (proxied at /api by Vite).

/** Score from White's point of view. Exactly one of cp / mate is set. */
export type Score = { cp?: number; mate?: number };

export interface EngineMove {
  uci: string;
  san: string;
  score: Score;
  depth: number;
  nodes: number;
  time_ms: number;
}

export interface Analysis {
  score: Score;
  best: string | null;
  best_san?: string | null;
  pv: string[];
  depth: number;
  result: string | null;
}

export interface PositionReq {
  fen?: string;
  moves: string[];
}

export interface MoveReq extends PositionReq {
  wtime?: number;
  btime?: number;
  winc?: number;
  binc?: number;
  movetime?: number;
}

export interface AnalyseReq extends PositionReq {
  movetime?: number;
  depth?: number;
}

async function post<T>(path: string, body: unknown, signal?: AbortSignal): Promise<T> {
  const res = await fetch(path, {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify(body),
    signal,
  });
  if (!res.ok) throw new Error(`${path}: ${res.status} ${await res.text()}`);
  return res.json() as Promise<T>;
}

export const api = {
  health: async (): Promise<{ engine: string }> => {
    const res = await fetch("/api/health");
    if (!res.ok) throw new Error(`health: ${res.status}`);
    return res.json();
  },
  move: (req: MoveReq, signal?: AbortSignal) => post<EngineMove>("/api/move", req, signal),
  analyse: (req: AnalyseReq, signal?: AbortSignal) => post<Analysis>("/api/analyse", req, signal),
};
