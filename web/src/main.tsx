import { createRoot } from "react-dom/client";

import { App } from "./App";
import "./styles.css";

// No <StrictMode>: its double-invoked effects would fire duplicate engine requests in dev.
createRoot(document.getElementById("root")!).render(<App />);
