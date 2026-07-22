#!/usr/bin/env bash
set -euo pipefail

TARGET_DIR="${1:-experiments}"
HOST_UID="${HOST_UID:-1000}"
HOST_GID="${HOST_GID:-1000}"

if [ ! -d "${TARGET_DIR}" ]; then
    echo "No experiment directory found: ${TARGET_DIR}"
    exit 0
fi

chown -R "${HOST_UID}:${HOST_GID}" "${TARGET_DIR}"

echo "Fixed ownership for ${TARGET_DIR} -> ${HOST_UID}:${HOST_GID}"
