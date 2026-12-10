import { useEffect, useState } from "react";

import { api } from "./api";
import { PlayPage } from "./pages/PlayPage";

type Tab = "play" | "analysis" | "coach";

export function App() {
  const [tab, setTab] = useState<Tab>("play");
  const [engine, setEngine] = useState<string | null>(null);
  const [offline, setOffline] = useState(false);

  useEffect(() => {
    api
      .health()
      .then((h) => setEngine(h.engine))
      .catch(() => setOffline(true));
  }, []);

  return (
    <div className="app">
      <header className="topbar">
        <div className="brand">
          <span className="brand__mark">♞</span> {engine ?? "Chess Engine"}
        </div>
        <nav className="tabs">
          <button className={`tab ${tab === "play" ? "tab--active" : ""}`} onClick={() => setTab("play")}>Play</button>
          <button className="tab" disabled title="Coming soon">Analysis</button>
          <button className="tab" disabled title="Coming soon">Coach</button>
        </nav>
      </header>

      <main className="content">
        {offline ? (
          <div className="card offline">
            <h2>Can't reach the engine server</h2>
            <p>
              Start it in another terminal: <code>cd server</code> then{" "}
              <code>.venv\Scripts\python -m uvicorn app:app --port 8000</code>, and reload.
            </p>
          </div>
        ) : engine ? (
          tab === "play" && <PlayPage engineName={engine} />
        ) : (
          <p className="muted">Connecting to engine…</p>
        )}
      </main>
    </div>
  );
}
