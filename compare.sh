#!/usr/bin/env bash
# Compare one SET_FEATURE write across several captures and show only the
# bytes that DIFFER — the core differential-RE step.
#
# Usage:
#   ./compare.sh <writeN> <cap1.pcapng> <cap2.pcapng> [cap3.pcapng ...]
#
# Example (the RGB triplet):
#   ./compare.sh 3 /tmp/c_red.pcapng /tmp/c_green.pcapng /tmp/c_blue.pcapng
# Example (the brightness byte):
#   ./compare.sh 2 /tmp/c_red100.pcapng /tmp/c_red50.pcapng /tmp/c_red10.pcapng
#
# writeN is 1-based: which of the 3 writes in the burst to look at.
# Rows printed = rows where at least one capture differs from the others.
# Nothing printed for a write = that write is byte-identical across all captures.

set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
EXTRACT="$HERE/extract_feature_writes.sh"

K="${1:?usage: $0 <writeN> <cap1.pcapng> <cap2.pcapng> [...]}"; shift
[ "$#" -ge 2 ] || { echo "need at least 2 captures to compare" >&2; exit 1; }

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# extract write K from each capture into tmp/<label>.col  (one 16-byte row per line)
labels=()
cols=()
for cap in "$@"; do
  [ -r "$cap" ] || { echo "cannot read $cap" >&2; exit 1; }
  label="$(basename "$cap" .pcapng)"
  labels+=("$label")
  "$EXTRACT" "$cap" > "$tmp/$label.txt" 2>/dev/null
  awk -v want="$K" '/^--- frame/{w++} w==want && !/^--- frame/{print}' \
      "$tmp/$label.txt" > "$tmp/$label.col"
  cols+=("$tmp/$label.col")
done

# paste the columns side by side, print rows where they are not all equal
echo "=== write $K — rows that differ across: ${labels[*]} ==="
paste -d'|' "${cols[@]}" | awk -F'|' -v L="${labels[*]}" '
  {
    diff=0
    for(i=2;i<=NF;i++) if($i!=$1){diff=1; break}
    if(diff){
      split(L,names," ")
      printf "row %2d\n", NR
      for(i=1;i<=NF;i++) printf "  %-10s %s\n", names[i]":", $i
    }
  }'
echo "(no rows above = write $K is identical across all captures)"
