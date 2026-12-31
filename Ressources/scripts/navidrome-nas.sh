#!/usr/bin/env bash
set -euo pipefail

SERVER="${1:?Usage: navidrome-nas.sh user@nas-host}"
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
remote_uid="$(id -u)"
remote_gid="$(id -g)"
sudo -n install -d -o "$remote_user" -g "$remote_group" /opt/navidrome /opt/navidrome/data /srv/media/music
sudo -n chown -R "$remote_uid:$remote_gid" /opt/navidrome/data
cd /opt/navidrome
touch .managed
if [[ ! -s .env ]]; then
  printf 'PUID=%s\nPGID=%s\n' "$remote_uid" "$remote_gid" >.env
fi

cat >docker-compose.yml <<'COMPOSE_FILE'
services:
  navidrome:
    container_name: navidrome
    image: navidrome/navidrome:latest
    restart: unless-stopped
    user: "${PUID}:${PGID}"
    ports:
      - "4533:4533"
    environment:
      ND_SCANSCHEDULE: 1h
    volumes:
      - ./data:/data
      - /srv/media/music:/music:ro
COMPOSE_FILE

sudo -n docker compose up -d
echo "Add music files under /srv/media/music on the NAS."
REMOTE_SCRIPT
