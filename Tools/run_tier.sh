#!/usr/bin/env bash
set -euo pipefail

# DHARANI: Monsoon & Steel — 6-tier launcher (Linux/macOS)
# Usage: ./run_tier.sh <phone_low|phone_mid|phone_high|pc_low|pc_mid|pc_high> [extra godot args...]

TIER="${1:-pc_mid}"
if [[ $# -gt 0 ]]; then
  shift
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="${SCRIPT_DIR}/../GodotProject"
GODOT_BIN="${GODOT_BIN:-godot}"

case "${TIER}" in
  phone_low)
    RENDERER="gl_compatibility"
    EXTRA_ARGS=(--resolution 960x540 --rendering-method "${RENDERER}")
    ;;
  phone_mid)
    RENDERER="mobile"
    EXTRA_ARGS=(--resolution 1280x720 --rendering-method "${RENDERER}")
    ;;
  phone_high)
    RENDERER="mobile"
    EXTRA_ARGS=(--resolution 1600x900 --rendering-method "${RENDERER}")
    ;;
  pc_low)
    RENDERER="gl_compatibility"
    EXTRA_ARGS=(--resolution 1280x720 --rendering-method "${RENDERER}")
    ;;
  pc_mid)
    RENDERER="forward_plus"
    EXTRA_ARGS=(--resolution 1920x1080 --rendering-method "${RENDERER}")
    ;;
  pc_high)
    RENDERER="forward_plus"
    EXTRA_ARGS=(--resolution 2560x1440 --rendering-method "${RENDERER}")
    ;;
  *)
    echo "Unknown tier: ${TIER}" >&2
    echo "Valid tiers: phone_low | phone_mid | phone_high | pc_low | pc_mid | pc_high" >&2
    exit 1
    ;;
esac

export DHARANI_QUALITY_TIER="${TIER}"
echo "Launching DHARANI tier='${TIER}' renderer='${RENDERER}' project='${PROJECT_DIR}'"
exec "${GODOT_BIN}" --path "${PROJECT_DIR}" "${EXTRA_ARGS[@]}" "$@" -- --tier="${TIER}"
