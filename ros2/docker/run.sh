#!/usr/bin/env bash
# Enter the Tejas ROS 2 Jazzy development container.
#
# The repo is mounted at /workspace, so anything you build or record
# there persists on your Mac (and is visible to git).
#
# Usage:
#   ./run.sh              # interactive shell
#   ./run.sh -c "ros2 topic list"
#
set -euo pipefail

REPO="${TEJAS_REPO:-$HOME/Tejas-Robot}"

if [ ! -d "$REPO" ]; then
  echo "Repo not found at $REPO" >&2
  echo "Set TEJAS_REPO=/path/to/repo and retry." >&2
  exit 1
fi

# -it only when attached to a terminal (so `./run.sh -c "..."` also works in scripts)
TTY_FLAGS="-i"
[ -t 0 ] && [ -t 1 ] && TTY_FLAGS="-it"

# `./run.sh -c "cmd"` -> run as bash -c "cmd"
if [ "${1:-}" = "-c" ]; then
  set -- bash "$@"
fi

exec docker run $TTY_FLAGS --rm \
  --name tejas-ros2 \
  -w /workspace \
  -v "$REPO:/workspace" \
  -e ROS_DOMAIN_ID="${ROS_DOMAIN_ID:-42}" \
  tejas-ros2:jazzy \
  "${@:-bash}"
