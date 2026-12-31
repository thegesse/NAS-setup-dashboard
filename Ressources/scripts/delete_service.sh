#!/usr/bin/env bash
set -euo pipefail

usage="usage: delete_service.sh <user@nas-host> <service-name>"
server="${1:?$usage}"
service="${2:?$usage}"

if [[ "$server" == -* || "$server" =~ [[:space:]] ]]; then
  echo "SSH target must be a user@host or SSH config alias." >&2
  exit 2
fi
if [[ ! "$service" =~ ^[A-Za-z0-9_-]+$ || "$service" == "all" ]]; then
  echo "A single valid service name is required." >&2
  exit 2
fi

ssh -T "$server" "sudo -n bash -s -- $service" <<'REMOTE_SCRIPT'
set -euo pipefail
shopt -s nullglob

target="${1:?A service name is required}"
if [[ ! "$target" =~ ^[A-Za-z0-9_-]+$ || "$target" == "all" ]]; then
  echo "A single valid service name is required." >&2
  exit 2
fi

found=0
for marker in /opt/*/.managed; do
  dir="${marker%/.managed}"
  name="${dir##*/}"
  [[ "$target" == "$name" ]] || continue
  found=1
  echo "Stopping $name"
  (cd "$dir" && docker compose down </dev/null)
  break
done

if [[ "$found" -eq 0 ]]; then
  echo "No managed service named '$target' was found." >&2
  exit 1
fi
REMOTE_SCRIPT
