#!/usr/bin/env bash
set -euo pipefail
patches=$(cd "$(dirname "$0")" && pwd)
source_dir="$patches/../../../external/MaliBridge"
case "$1" in
    client) script=build-client-linux.sh ;;
    server) script=build-server-android.sh ;;
    *) echo "expected client or server" >&2; exit 2 ;;
esac
shift
stage=$(mktemp -d "${TMPDIR:-/tmp}/dd-malibridge.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
cp -R "$source_dir"/{client,common,scripts,server,tests,third_party} "$stage/"
bash "$patches/../apply-series.sh" "$patches" "$stage"
bash "$stage/scripts/$script" "$@"
