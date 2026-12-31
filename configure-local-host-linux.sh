#!/bin/sh
set -eu

hostname="crow-server-setup.local"
hosts_file="/etc/hosts"

show_start_instructions() {
  printf '\nBuild and start Crow Server Setup from the project root:\n'
  printf '  make\n'
  printf "  sudo setcap 'cap_net_bind_service=+ep' ./main\n"
  printf '  make run\n'
  printf 'Then open http://%s\n' "$hostname"
}

if [ "$(id -u)" -ne 0 ]; then
  printf '%s\n' "Run this script with sudo to update ${hosts_file}." >&2
  exit 1
fi

if awk -v hostname="$hostname" '$1 !~ /^#/ && $1 == "127.0.0.1" { for (i = 2; i <= NF; i++) if ($i == hostname) found = 1 } END { exit !found }' "$hosts_file"; then
  printf '%s is already mapped to 127.0.0.1.\n' "$hostname"
  show_start_instructions
  exit 0
fi

if awk -v hostname="$hostname" '$1 !~ /^#/ { for (i = 2; i <= NF; i++) if ($i == hostname) found = 1 } END { exit !found }' "$hosts_file"; then
  printf '%s already appears in %s with another address; resolve that entry first.\n' "$hostname" "$hosts_file" >&2
  exit 1
fi

printf '\n127.0.0.1 %s\n' "$hostname" >> "$hosts_file"
printf 'Mapped %s to 127.0.0.1.\n' "$hostname"
show_start_instructions
