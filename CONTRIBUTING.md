# Contributing to Logistics Network Optimizer

Thank you for your interest in contributing! This guide explains how to get started.

---

## Ways to Contribute

- 🐛 **Bug reports** — open an Issue with steps to reproduce
- 💡 **Feature requests** — open an Issue describing the use case
- 🔧 **Code contributions** — fork, branch, implement, PR
- 📖 **Documentation** — fix typos, improve explanations, add examples

---

## Development Setup

```bash
git clone https://github.com/YOUR_USERNAME/logistics-network-optimizer.git
cd logistics-network-optimizer

# Build backend
cd backend
g++ -std=c++17 -O2 -o server main.cpp      # Linux/macOS
g++ -std=c++17 -O2 -o server.exe main.cpp -lws2_32  # Windows
```

Open `frontend/index.html` in a browser. No frontend build step needed.

---

## Branch Naming

| Type | Pattern | Example |
|------|---------|---------|
| Feature | `feature/<name>` | `feature/astar-pathfinding` |
| Bug fix | `fix/<name>` | `fix/knapsack-off-by-one` |
| Docs | `docs/<name>` | `docs/floyd-warshall-explainer` |
| Refactor | `refactor/<name>` | `refactor/graph-header` |

---

## Coding Guidelines

### C++ (backend)
- Standard: **C++17**
- Every algorithm goes in its own header under `backend/algorithms/`
- Include a `struct <Name>Step` for step-by-step replay trace
- Include a `struct <Name>Result` returned from the algorithm function
- Avoid global mutable state
- Add timing via `timer.h` — wrap the core loop only

### JavaScript (frontend)
- Vanilla JS, no frameworks, no build tools
- API calls live in `api.js` only — keep `ui.js` and `map.js` UI-only
- Use `async/await` for all fetch calls

---

## Pull Request Checklist

Before opening a PR, confirm:

- [ ] Code compiles with `g++ -std=c++17 -O2 -Wall`
- [ ] New algorithm has a corresponding API endpoint in `main.cpp`
- [ ] New endpoint is documented in `docs/API.md`
- [ ] Frontend can call and display the result (even if minimal)
- [ ] `sample_input.json` updated if new input fields are needed
- [ ] No compiled binaries committed (`.exe`, `.o`, `server`)

---

## Reporting Bugs

Please include:
1. OS and compiler version
2. Steps to reproduce
3. Expected vs actual output
4. Relevant server log output or browser console errors
