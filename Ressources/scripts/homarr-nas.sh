#!/usr/bin/env bash
set -euo pipefail

SERVER="${1:?Usage: homarr-nas.sh user@nas-host}"
if [[ "$SERVER" == -* || "$SERVER" =~ [[:space:]] ]]; then
  echo "SSH target must be a user@host or SSH config alias." >&2
  exit 2
fi

ssh "$SERVER" 'bash -s' <<'REMOTE_SCRIPT'
set -euo pipefail

if ! command -v docker >/dev/null 2>&1 || ! sudo -n docker compose version >/dev/null 2>&1; then
  sudo -n apt-get update
  sudo -n apt-get install -y ca-certificates curl openssl
  curl -fsSL https://get.docker.com | sudo -n sh
fi

if ! sudo -n docker compose version >/dev/null 2>&1; then
  echo "Docker Engine and the Compose plugin are required." >&2
  exit 1
fi

remote_user="$(id -un)"
remote_group="$(id -gn)"
sudo -n install -d -o "$remote_user" -g "$remote_group" /opt/homarr
cd /opt/homarr
touch .managed

if [[ ! -s .env ]]; then
  (umask 077; printf 'SECRET_ENCRYPTION_KEY=%s\n' "$(openssl rand -hex 32)" >.env)
fi

cat >docker-compose.yml <<'COMPOSE_FILE'
services:
  homarr:
    container_name: homarr
    image: ghcr.io/homarr-labs/homarr:latest
    restart: unless-stopped
    ports:
      - "7575:7575"
    volumes:
      - ./appdata:/appdata
    environment:
      - SECRET_ENCRYPTION_KEY=${SECRET_ENCRYPTION_KEY}
COMPOSE_FILE

sudo -n docker compose up -d
REMOTE_SCRIPT
