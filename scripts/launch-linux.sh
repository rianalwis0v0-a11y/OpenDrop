#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
export OPENDROP_INSTALL_DIR="${OPENDROP_INSTALL_DIR:-${HOME}/.local/lib/opendrop}"
bash "$SCRIPT_DIR/update-linux.sh"
exec "$OPENDROP_INSTALL_DIR/opendrop-linux-x86_64-controller" "$@"
