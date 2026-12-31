# Frontend development

See the repository-root [README](../../README.md) for platform prerequisites and dashboard startup steps.

For Vite hot reload on Linux, start the C backend from the repository root with `make`, then run these commands from this directory:

```sh
npm ci
npm run dev
```

Build the backend from the repository root with `make`, grant it permission to bind port 80 as described in the root README, then start `./main` from that root. Vite serves the development UI at <http://localhost:5173> and proxies API requests to the backend on port 80.
