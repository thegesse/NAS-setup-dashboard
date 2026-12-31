#!/usr/bin/env bash
set -euo pipefail

SERVER="${1:?Usage: nextcloud-nas.sh user@nas-host}"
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
if ! command -v openssl >/dev/null 2>&1; then
  sudo -n apt-get update
  sudo -n apt-get install -y openssl
fi

remote_user="$(id -un)"
remote_group="$(id -gn)"
sudo -n install -d -o "$remote_user" -g "$remote_group" /opt/nextcloud
cd /opt/nextcloud
touch .managed
if [[ ! -s .env ]]; then
  db_password="$(openssl rand -hex 32)"
  root_password="$(openssl rand -hex 32)"
  (umask 077; printf 'MYSQL_PASSWORD=%s\nMYSQL_ROOT_PASSWORD=%s\n' "$db_password" "$root_password" >.env)
fi
chmod 600 .env

cat >docker-compose.yml <<'COMPOSE_FILE'
services:
  db:
    container_name: nextcloud-db
    image: mariadb:11.4
    restart: unless-stopped
    command: --transaction-isolation=READ-COMMITTED --binlog-format=ROW
    environment:
      MYSQL_DATABASE: nextcloud
      MYSQL_USER: nextcloud
      MYSQL_PASSWORD: ${MYSQL_PASSWORD}
      MYSQL_ROOT_PASSWORD: ${MYSQL_ROOT_PASSWORD}
    volumes:
      - ./database:/var/lib/mysql
    healthcheck:
      test: ["CMD", "healthcheck.sh", "--connect", "--innodb_initialized"]
      interval: 10s
      timeout: 5s
      retries: 10
  nextcloud:
    container_name: nextcloud
    image: nextcloud:apache
    restart: unless-stopped
    depends_on:
      db:
        condition: service_healthy
    ports:
      - "8080:80"
    environment:
      MYSQL_HOST: db
      MYSQL_DATABASE: nextcloud
      MYSQL_USER: nextcloud
      MYSQL_PASSWORD: ${MYSQL_PASSWORD}
    volumes:
      - ./html:/var/www/html
COMPOSE_FILE

sudo -n docker compose up -d
echo "Open http://<nas-address>:8080 and finish the Nextcloud setup. Select MySQL/MariaDB and use database host db, database nextcloud, user nextcloud, and the password stored in /opt/nextcloud/.env."
REMOTE_SCRIPT
