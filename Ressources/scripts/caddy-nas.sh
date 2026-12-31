#!/usr/bin/env bash
set -euo pipefail

SERVER="${1:?Usage: caddy-nas.sh user@nas-host}"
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
sudo -n install -d -o "$remote_user" -g "$remote_group" /opt/caddy/conf
sudo -n chown "$remote_user:$remote_group" /opt/caddy /opt/caddy/conf
cd /opt/caddy
touch .managed
if [[ ! -s conf/Caddyfile ]]; then
  cat >conf/Caddyfile <<'CADDY_FILE'
:80 {
    respond "Caddy is running. Configure a hostname and reverse_proxy target."
}
CADDY_FILE
fi

cat >docker-compose.yml <<'COMPOSE_FILE'
services:
  caddy:
    container_name: caddy
    image: caddy:2
    restart: unless-stopped
    ports:
      - "80:80"
      - "443:443"
      - "443:443/udp"
    volumes:
      - ./conf:/etc/caddy:ro
      - ./data:/data
      - ./config:/config
COMPOSE_FILE

sudo -n docker compose up -d
REMOTE_SCRIPT
