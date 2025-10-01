#!/usr/bin/env bash
set -e

ACTION="$1"

if [[ -z "$ACTION" ]]; then
    echo "Usage: $0 [install|uninstall]"
    exit 1
fi

if [[ "$ACTION" == "install" ]]; then
    gcc main.c functions.c -o el
    mv el "$HOME/.local/bin"
elif [[ "$ACTION" == "uninstall" ]]; then
    rm -f "$HOME/.local/bin/el"
else
    echo "Unknown action: $ACTION"
    echo "Usage: $0 [install|uninstall]"
    exit 1
fi
