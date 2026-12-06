#!/usr/bin/env bash
# Turn a capture's 3 SET_FEATURE writes into a C source file of byte arrays,
# ready to replay verbatim with hid_send_feature_report().
#
# Usage:  ./capture_to_c.sh /tmp/c_red100.pcapng > rgb_frames.h
#
# Produces: frame_1[], frame_2[], frame_3[] (each 520 bytes, buf[0]=0x06),
# plus a frames[]/frame_lens[] table and offset #defines for the fields
# you have decoded so far.

set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
EXTRACT="$HERE/extract_feature_writes.sh"
F="${1:?usage: $0 <capture.pcapng>}"

tmp="$(mktemp)"; trap 'rm -f "$tmp"' EXIT
"$EXTRACT" "$F" > "$tmp" 2>/dev/null

echo "/* generated from $(basename "$F") by capture_to_c.sh */"
echo "#ifndef RGB_FRAMES_H"
echo "#define RGB_FRAMES_H"
echo
echo "/* decoded field offsets (within a 520-byte write, buf[0]=report id 0x06) */"
echo "#define OFF_R   29   /* write 3: red   channel, 0-255 */"
echo "#define OFF_G   30   /* write 3: green channel, 0-255 */"
echo "#define OFF_B   31   /* write 3: blue  channel, 0-255 */"
echo "#define OFF_BRIGHT 66 /* write 2: brightness level, 1-4 */"
echo

n=0
awk '/^--- frame/{w++} w>0 && !/^--- frame/{print > "/dev/stdout"}' "$tmp" >/dev/null 2>&1 || true

# emit each write as frame_N[]
getwrite() { awk -v want="$1" '/^--- frame/{w++} w==want && !/^--- frame/{print}' "$tmp"; }
for K in 1 2 3; do
  bytes=$(getwrite "$K" | tr -s ' ' '\n' | grep .)
  [ -z "$bytes" ] && continue
  cnt=$(echo "$bytes" | grep -c .)
  n=$K
  echo "static const unsigned char frame_${K}[${cnt}] = {"
  echo "$bytes" | awk '{printf "0x%s, ", $1; if(NR%12==0) printf "\n"}'
  echo
  echo "};"
  echo
done

echo "static const unsigned char *frames[] = { frame_1, frame_2, frame_3 };"
echo "static const int frame_lens[] = { sizeof frame_1, sizeof frame_2, sizeof frame_3 };"
echo "#define NUM_FRAMES 3"
echo
echo "#endif /* RGB_FRAMES_H */"
