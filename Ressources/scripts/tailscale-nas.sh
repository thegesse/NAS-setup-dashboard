#!/usr/bin/env bash
set -euo pipefail

SERVER="${1:?Usage: tailscale-nas.sh user@nas-host}"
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
sudo -n install -d -o "$remote_user" -g "$remote_group" /opt/tailscale
cd /opt/tailscale
touch .managed
if [[ ! -e .env ]]; then
  (umask 077; printf 'TS_AUTHKEY=\n' >.env)
fi
chmod 600 .env

cat >docker-compose.yml <<'COMPOSE_FILE'
services:
  tailscale:
    container_name: tailscale
    image: tailscale/tailscale:stable
    hostname: nas
    restart: unless-stopped
    network_mode: host
    environment:
      TS_STATE_DIR: /var/lib/tailscale
      TS_AUTHKEY: ${TS_AUTHKEY}
    volumes:
      - ./state:/var/lib/tailscale
    devices:
      - /dev/net/tun:/dev/net/tun
    cap_add:
      - NET_ADMIN
      - NET_RAW
COMPOSE_FILE

sudo -n docker compose up -d
echo "Set TS_AUTHKEY in /opt/tailscale/.env and run sudo docker compose up -d, or authenticate interactively with sudo docker compose exec tailscale tailscale up."
REMOTE_SCRIPT
