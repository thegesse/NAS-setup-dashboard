#!/bin/sh
set -eu

if [ "$(id -u)" -eq 0 ]; then
  printf '%s\n' 'Run this installer as your normal user. It will use sudo only for hostname and port setup.' >&2
  exit 1
fi

project_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$project_root"

if command -v ss >/dev/null 2>&1; then
  port_listener=$(ss -H -ltn 'sport = :80' 2>/dev/null || true)
  if [ -n "$port_listener" ]; then
    printf '%s\n' 'Port 80 already has a listening service. Stop it, then rerun this installer.' >&2
    printf '%s\n' "$port_listener" >&2
    exit 1
  fi
fi

for command_name in gcc make pkg-config node npm sudo setcap; do
  if ! command -v "$command_name" >/dev/null 2>&1; then
    printf 'Missing prerequisite: %s\n' "$command_name" >&2
    printf 'Install the Linux prerequisites listed in README.md, then run this installer again.\n' >&2
    exit 1
  fi
done

if ! pkg-config --exists libmicrohttpd libcjson libcurl; then
  printf '%s\n' 'Missing development libraries: libmicrohttpd, cJSON, or libcurl.' >&2
  printf 'Install the Linux prerequisites listed in README.md, then run this installer again.\n' >&2
  exit 1
fi

if ! node -e 'const [major, minor] = process.versions.node.split(".").map(Number); process.exit(major > 22 || (major === 22 && minor >= 12) ? 0 : 1)'; then
  printf 'Node.js 22.12 or newer is required; found %s.\n' "$(node --version)" >&2
  exit 1
fi

printf '%s\n' 'Installing frontend dependencies...'
npm ci --prefix "$project_root/Ui/server-guide-ui"

printf '%s\n' 'Configuring the local dashboard hostname...'
sudo sh "$project_root/configure-local-host-linux.sh"

printf '%s\n' 'Building the backend...'
make

printf '%s\n' 'Granting the dashboard permission to bind port 80...'
sudo setcap 'cap_net_bind_service=+ep' "$project_root/main"

printf '%s\n' 'Starting Crow Server Setup at http://crow-server-setup.local'
exec make run
