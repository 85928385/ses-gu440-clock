#!/bin/sh
# Explicit board + panel selection. Never guess an unknown suffix or flash a device.
set -eu
cd "$(dirname "$0")"
if [ "$#" -eq 2 ]; then
    board=$(printf '%s' "$1" | tr '[:upper:]' '[:lower:]')
    panel=$(printf '%s' "$2" | tr '[:lower:]' '[:upper:]')
    case "${panel#SE2213}" in
        FS|FS091|FS093) family=fs ;;
        JS|JS0E1|JS0C2|JS072) family=js ;;
        *) family=unknown ;;
    esac
    case "$board:$family" in
        cc2510:fs) exec sh cc2510/build.sh canvas ;;
        cc2510:js) exec sh cc2510/build.sh canvas-js ;;
        efr32fg22:js) exec sh efr32fg22/build.sh clean ;;
        efr32fg22:fs) exec sh efr32fg22/build.sh fs ;;
    esac
fi
echo 'Use: sh firmware/build.sh <cc2510|efr32fg22> <FS091|FS093|JS0E1|JS0C2|JS072>' >&2
exit 2
