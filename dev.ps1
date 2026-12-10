# Starts the engine server and the web app in two new terminal windows.
#   .\dev.ps1            then open http://localhost:5173
# Rebuild the engine (mingw32-make in engine/) and re-run this to pick up changes.
$root = $PSScriptRoot

if (-not (Test-Path "$root\engine\chess.exe")) {
    Write-Host "Building engine..."
    Push-Location "$root\engine"; mingw32-make; Pop-Location
}

# Stop a previous server so it releases the old engine copy.
Get-Process python -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -like "$root\server\.venv\*" } |
    Stop-Process -Force -Confirm:$false

Start-Process powershell -ArgumentList '-NoExit', '-Command',
    "cd '$root\server'; .\.venv\Scripts\python -m uvicorn app:app --port 8000"
Start-Process powershell -ArgumentList '-NoExit', '-Command',
    "cd '$root\web'; npm run dev"

Write-Host "Server: http://localhost:8000   Web: http://localhost:5173"
