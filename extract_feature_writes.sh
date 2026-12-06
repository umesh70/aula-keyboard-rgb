#!/usr/bin/env bash
# Extract every SET_FEATURE write the AULA app sends to the keyboard from a pcapng.
# Usage:  ./extract_feature_writes.sh /tmp/rgb_green.pcapng  > green.txt
# Then diff two outputs:  diff red.txt green.txt
#
# A SET_REPORT/Feature control-OUT has setup bytes starting 21 09 .. 03 (Feature).
# We match class control-OUT transfers (bmRequestType 0x21) and print the payload
# that follows the 64-byte usbmon header in each frame, one transfer per block.

set -euo pipefail
F="${1:?usage: $0 <capture.pcapng>}"

# frame numbers of the host->device class control transfers (the writes)
frames=$(tshark -r "$F" -Y "usb.bmRequestType==0x21 && usb.transfer_type==0x02" \
         -T fields -e frame.number 2>/dev/null)

if [ -z "$frames" ]; then
  echo "no SET_FEATURE (class control-OUT) writes found in $F" >&2
  exit 1
fi

for fn in $frames; do
  # tshark -x prints TWO hex blocks (raw frame + a reassembled copy), each
  # restarting at offset 0000. We must read ONLY the first block (the real
  # frame = 64-byte usbmon header + 520 data), or the streams double up and
  # byte offsets go wrong. Take block 1 only, then skip 64 header bytes.
  bytes=$(tshark -r "$F" -Y "frame.number==$fn" -x 2>/dev/null \
          | awk '/^0000  / { blk++ } blk>1 { exit } /^[0-9a-f]{4}  /' \
          | cut -c7-54 | tr '\n' ' ' | tr -s ' ' | sed 's/ $//')
  payload=$(echo "$bytes" | tr ' ' '\n' | sed -n '65,$p')
  cnt=$(echo "$payload" | grep -c .)
  echo "--- frame $fn  (payload $cnt bytes) ---"
  echo "$payload" | tr '\n' ' ' | fold -s -w 48
  echo
done
