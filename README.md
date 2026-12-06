# aula-keyboard-rgb

Controlling the RGB backlight of an **AULA F87 PRO** gaming keyboard
(USB `258a:010c`, enumerates as "BY Tech Gaming Keyboard") from **Linux**, in C,
using `hidapi` — because the vendor's configuration software is Windows-only.

This is a learning / reverse-engineering project. The keyboard's RGB protocol is
proprietary, so it was worked out from scratch by reading the HID report
descriptor and sniffing the vendor app's USB traffic.

_Last updated: 2026-12-06 — solid-colour + brightness control working._

## What works today

- Set the whole keyboard to any solid colour and brightness from your own code:
  ```bash
  gcc -Wall -I. test.c -o hid_test $(pkg-config --cflags --libs hidapi-hidraw)
  ./hid_test 255 0 0 4     # R G B brightness(1-4)   -> solid red, full brightness
  ./hid_test 0 255 0       # solid green
  ./hid_test               # replay the captured red sequence verbatim
  ```
  No vendor software involved — just `hidapi` talking to the keyboard's vendor
  Feature channel (Report ID 6, 520-byte writes).

## What was decoded

| Field       | Where                         | Encoding              |
|-------------|-------------------------------|-----------------------|
| Red/Green/Blue | write 3, offsets 29 / 30 / 31 | raw 0-255 per channel |
| Brightness  | write 2, offset 66            | level 1-4             |

One "apply" = 3 Feature writes of 520 bytes each (every one starts with report
id `0x06`). The writes must be **paced** (a few ms apart) or the firmware stalls
and blanks the backlight.

## Start here: `notes.ipynb`

**`notes.ipynb` is the real documentation.** It is a worked, step-by-step
notebook that explains everything from first principles, in order:

1. How HID report descriptors work (interfaces, collections, usage pages, report IDs).
2. A byte-by-byte decode of this keyboard's own 240-byte descriptor, and how the
   7 report IDs map out.
3. The capture toolchain (usbmon + tshark, the Secure Boot / Wine / udev gotchas).
4. The differential-capture method used to decode colour and brightness.
5. The C replay milestone and the firmware-pacing fix.

If you want to understand *how* any of this was figured out — or apply the same
method to a different keyboard — read the notebook top to bottom. Open it with:

```bash
jupyter notebook notes.ipynb     # or VS Code / any .ipynb viewer
```

## Files

| File                        | Purpose |
|-----------------------------|---------|
| `notes.ipynb`               | Full explanation and reverse-engineering journal (read this) |
| `test.c`                    | The C driver: opens the device and sends colour/brightness |
| `rgb_frames.h`              | Captured 520-byte write sequence as C arrays + field offsets |
| `extract_feature_writes.sh` | Pull every SET_FEATURE write out of a `.pcapng` capture |
| `compare.sh`                | Diff one write across several captures (the differential-RE engine) |
| `capture_to_c.sh`           | Turn a capture into `rgb_frames.h` |

## Requirements

- Linux with `hidapi` (`libhidapi-dev`), `gcc`, `pkg-config`
- For capturing/decoding more of the protocol: `usbmon`, `tshark`/Wireshark
- A udev rule so you can talk to the device without root:
  ```
  # /etc/udev/rules.d/99-aula.rules
  SUBSYSTEM=="hidraw", ATTRS{idVendor}=="258a", ATTRS{idProduct}=="010c", MODE="0666"
  SUBSYSTEM=="usb",    ATTRS{idVendor}=="258a", ATTRS{idProduct}=="010c", MODE="0666"
  ```
  then `sudo udevadm control --reload-rules && sudo udevadm trigger`.

## Status / next steps

Solid-colour control is done. Still to decode (see the end of `notes.ipynb`):
per-key colours, reading current state back, and the `5a a5` framing / commit
bytes so packets can be built from scratch rather than replayed.

## License

MIT — see [LICENSE](LICENSE). You're free to use and build on this; please keep
the copyright notice and credit the original author.
