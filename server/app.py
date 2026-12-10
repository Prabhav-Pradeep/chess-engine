"""HTTP API in front of the C++ engine.

The engine speaks UCI over stdin/stdout; python-chess drives it and also
gives us move legality, SAN notation and (later) PGN parsing.

Run:  .venv\\Scripts\\python -m uvicorn app:app --port 8000
"""

from __future__ import annotations

import shutil
import threading
import time
from contextlib import asynccontextmanager
from pathlib import Path

import chess
import chess.engine
from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field

HERE = Path(__file__).resolve().parent
ENGINE_BUILD = HERE.parent / "engine" / "chess.exe"
ENGINE_BIN = HERE / "bin"


def install_engine_copy() -> Path:
    """Run a *copy* of the engine binary.

    Windows locks a running .exe, so running engine/chess.exe directly would
    make `mingw32-make` fail with "Permission denied" while the server is up.
    With a copy you can rebuild freely; restart the server to pick it up.
    """
    if not ENGINE_BUILD.exists():
        raise RuntimeError(f"engine not built: {ENGINE_BUILD} (run mingw32-make in engine/)")
    ENGINE_BIN.mkdir(exist_ok=True)
    target = ENGINE_BIN / "engine.exe"
    try:
        shutil.copy2(ENGINE_BUILD, target)
    except PermissionError:  # an old copy is still running somewhere
        target = ENGINE_BIN / f"engine-{int(time.time())}.exe"
        shutil.copy2(ENGINE_BUILD, target)
    return target


class Engine:
    """One engine process. A UCI engine runs one search at a time, hence the lock."""

    def __init__(self, path: Path):
        self.proc = chess.engine.SimpleEngine.popen_uci(str(path))
        self.lock = threading.Lock()
        self.name = self.proc.id.get("name", "engine")

    def play(self, board: chess.Board, limit: chess.engine.Limit) -> chess.engine.PlayResult:
        with self.lock:
            return self.proc.play(board, limit, info=chess.engine.INFO_ALL)

    def analyse(self, board: chess.Board, limit: chess.engine.Limit) -> chess.engine.InfoDict:
        with self.lock:
            return self.proc.analyse(board, limit)

    def close(self) -> None:
        try:
            self.proc.quit()
        except Exception:
            pass


# Two processes, so the eval bar can update while the engine thinks about its move.
engines: dict[str, Engine] = {}


@asynccontextmanager
async def lifespan(_: FastAPI):
    path = install_engine_copy()
    engines["play"] = Engine(path)
    engines["analysis"] = Engine(path)
    yield
    for e in engines.values():
        e.close()


app = FastAPI(title="chess engine server", lifespan=lifespan)
app.add_middleware(CORSMiddleware, allow_origins=["http://localhost:5173"], allow_methods=["*"], allow_headers=["*"])


# ------------------------------------------------------------------ helpers


class PositionIn(BaseModel):
    fen: str = chess.STARTING_FEN
    moves: list[str] = Field(default_factory=list, description="UCI moves played from `fen`")


def build_board(p: PositionIn) -> chess.Board:
    try:
        board = chess.Board(p.fen)
        for m in p.moves:
            board.push_uci(m)
    except ValueError as e:
        raise HTTPException(400, f"bad position: {e}") from e
    return board


def score_json(score: chess.engine.PovScore | None) -> dict:
    """Score from WHITE's point of view: {"cp": 35} or {"mate": -3}."""
    if score is None:
        return {"cp": 0}
    w = score.white()
    return {"mate": w.mate()} if w.is_mate() else {"cp": w.score()}


def game_over_json(board: chess.Board) -> dict:
    outcome = board.outcome(claim_draw=True)
    assert outcome is not None
    score = {"mate": 0} if outcome.termination == chess.Termination.CHECKMATE else {"cp": 0}
    return {"score": score, "best": None, "pv": [], "depth": 0, "result": outcome.result(),
            "termination": outcome.termination.name.lower()}


# ------------------------------------------------------------------ routes


@app.get("/api/health")
def health() -> dict:
    return {"engine": engines["play"].name}


class MoveIn(PositionIn):
    wtime: int | None = None  # ms left on the clocks
    btime: int | None = None
    winc: int = 0
    binc: int = 0
    movetime: int | None = None  # or: think exactly this long (ms)


@app.post("/api/move")
def engine_move(req: MoveIn) -> dict:
    """The engine picks a move in this position."""
    board = build_board(req)
    if board.is_game_over(claim_draw=True):
        raise HTTPException(400, "game is over")
    if req.movetime is not None:
        limit = chess.engine.Limit(time=req.movetime / 1000)
    elif req.wtime is not None and req.btime is not None:
        limit = chess.engine.Limit(white_clock=req.wtime / 1000, black_clock=req.btime / 1000,
                                   white_inc=req.winc / 1000, black_inc=req.binc / 1000)
    else:
        limit = chess.engine.Limit(time=1.0)

    t0 = time.perf_counter()
    result = engines["play"].play(board, limit)
    elapsed = int((time.perf_counter() - t0) * 1000)
    if result.move is None:
        raise HTTPException(500, "engine returned no move")
    return {
        "uci": result.move.uci(),
        "san": board.san(result.move),
        "score": score_json(result.info.get("score")),
        "depth": result.info.get("depth", 0),
        "nodes": result.info.get("nodes", 0),
        "time_ms": elapsed,
    }


class AnalyseIn(PositionIn):
    movetime: int = 300
    depth: int | None = None


@app.post("/api/analyse")
def analyse(req: AnalyseIn) -> dict:
    """Evaluation + best move for the eval bar and hint arrows."""
    board = build_board(req)
    if board.is_game_over(claim_draw=True):
        return game_over_json(board)
    limit = chess.engine.Limit(depth=req.depth) if req.depth else chess.engine.Limit(time=req.movetime / 1000)
    info = engines["analysis"].analyse(board, limit)
    pv = info.get("pv", [])
    return {
        "score": score_json(info.get("score")),
        "best": pv[0].uci() if pv else None,
        "best_san": board.san(pv[0]) if pv else None,
        "pv": [m.uci() for m in pv],
        "depth": info.get("depth", 0),
        "result": None,
    }
