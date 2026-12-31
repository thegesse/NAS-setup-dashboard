#!/usr/bin/env bash
set -euo pipefail

SERVER="${1:?Usage: uptime-kuma-nas.sh user@nas-host}"
if [[ "$SERVER" == -* || "$SERVER" =~ [[:space:]] ]]; then
  echo "SSH target must be a user@host or SSH config alias." >&2
  exit 2
fi

ssh "$SERVER" 'bash -s' <<'REMOTE_SCRIPT'
set -euo pipefail

if ! command -v docker >/dev/null 2>&1 || ! sudo -n docker compose version >/dev/null 2>&1; then
  sudo -n apt-get update
  sudo -n apt-get install -y ca-certificates curl
  curl -fsSL https://get.docker.com | sudo -n sh
fi

if ! sudo -n docker compose version >/dev/null 2>&1; then
  echo "Docker Engine and the Compose plugin are required." >&2
  exit 1
fi

remote_user="$(id -un)"
remote_group="$(id -gn)"
sudo -n install -d -o "$remote_user" -g "$remote_group" /opt/uptime-kuma
cd /opt/uptime-kuma
touch .managed

cat >docker-compose.yml <<'COMPOSE_FILE'
services:
  uptime-kuma:
    container_name: uptime-kuma
    image: louislam/uptime-kuma:2
    restart: unless-stopped
    ports:
      - "3001:3001"
    volumes:
      - ./data:/app/data
COMPOSE_FILE

sudo -n docker compose up -d
REMOTE_SCRIPT
