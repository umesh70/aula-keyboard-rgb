# Setup: capturing and decoding the AULA F87 RGB protocol

This is the end-to-end method behind the project: how the keyboard's USB
traffic was captured with **usbmon + Wireshark/tshark**, how the colour and
brightness writes were isolated, and how they were decoded by **differential
capture**. It documents a process that worked on Ubuntu (kernel 6.14); the
same approach applies to most vendor-specific USB HID devices on Linux.

The narrative decode (what each field turned out to mean, in order) lives in
`notes.ipynb`. This file is the reproducible how-to.

---

## Why we had to sniff at all

The AULA F87 PRO (`258a:010c`, enumerates as "BY Tech Gaming Keyboard") speaks
a **proprietary vendor protocol** over a write-only HID Feature channel. There
is no public spec, and the configuration app is Windows-only. The only way to
learn the protocol was to watch the vendor app talk to the keyboard and work
backwards from the bytes.

The plan:

1. Run the vendor app so it emits real "set colour" / "set brightness" traffic.
2. Record that USB traffic on Linux.
3. Isolate the writes that carry the settings.
4. Change **one** setting at a time and diff the captures to see which bytes
   encode what.
5. Replay the decoded bytes from our own code.

---

## 0. Prerequisites

```bash
sudo apt install wireshark tshark        # capture + CLI analysis
# Wine Staging (to run the Windows vendor app) is installed in section 3 below
```

Add yourself to the `wireshark` group (so you can capture without root), then
log out/in:

```bash
sudo usermod -aG wireshark "$USER"
```

---

## 1. Enable usbmon (the USB capture backend)

`usbmon` is the kernel facility that lets Wireshark see USB traffic. Load it:

```bash
sudo modprobe usbmon
```

**Secure Boot gotcha.** With Secure Boot on, the kernel runs in *lockdown
(integrity) mode*, which blocks usbmon's debugfs interface — Wireshark will
show the `usbmonN` interfaces but capture nothing. Check and disable Secure
Boot in firmware if needed:

```bash
mokutil --sb-state        # want: "SecureBoot disabled"
```

---

## 2. Find which bus the keyboard is on

```bash
lsusb | grep -i 258a
# Bus 001 Device 0XX: ID 258a:010c  ...
```

The **bus number is what matters**: bus 001 -> capture on interface
`usbmon1`. (The *device* number drifts every time you replug, so don't pin to
it — always re-check with `lsusb`.)

---

## 3. Generate traffic with the vendor app

We need the Windows configuration app to emit real traffic, so it has to run
under Wine. **Use Wine Staging, not Ubuntu's packaged `wine` (9.0).** The
distro build filters HID devices through winebus and the keyboard never shows
up inside the app; Staging exposes it. (More on why in `notes.ipynb`.)

### Install Wine Staging (WineHQ repo, Ubuntu "noble")

```bash
# 1. enable 32-bit packages (Wine needs them)
sudo dpkg --add-architecture i386

# 2. add WineHQ's signing key and repo
sudo mkdir -pm755 /etc/apt/keyrings
sudo wget -O /etc/apt/keyrings/winehq-archive.key https://dl.winehq.org/wine-builds/winehq.key
sudo wget -NP /etc/apt/sources.list.d/ \
     https://dl.winehq.org/wine-builds/ubuntu/dists/noble/winehq-noble.sources

# 3. install the staging branch
sudo apt update
sudo apt install --install-recommends -y winehq-staging

wine --version          # expect: wine-<ver> (Staging)
```

(On a release the distro codename changes — swap `noble` for your Ubuntu
release's codename in the repo URL. `lsb_release -cs` prints it.)

### Run the vendor app

```bash
# first launch initialises the Wine prefix (~/.wine); let it finish
wine ~/Downloads/AULA_F87_Software.exe
```

If the app crashes on launch with an X11 `BadWindow` / `X_CreateWindow` error,
run it inside a Wine virtual desktop instead — that gives it one stable
top-level window and sidesteps the crash:

```bash
wine explorer /desktop=aula,1280x800 ~/Downloads/AULA_F87_Software.exe
```

If a *previous* run is still alive (a stale `wineserver` / `OemDrv.exe` from
hours ago), kill it first, then relaunch:

```bash
wineserver -k           # stops wineserver + all processes in the prefix
```

The downloaded `.exe` is untrusted vendor software — run it as your normal
user under Wine (never root), and keep it in its own download directory.

### Capture discipline

With the app open, change exactly **one** thing per capture (one colour, or one
brightness step) and hit Apply **once**. That one-variable-per-capture habit is
what makes the later diffing unambiguous.

---

## 4. Capture the traffic

GUI: open Wireshark, pick the `usbmon1` interface, start capture, change the
setting in the app, stop.

CLI (what the scripts here assume) — capture to `/tmp`, because tshark often
can't write under `$HOME` due to permissions:

```bash
sudo tshark -i usbmon1 -w /tmp/c_red.pcapng
# ...change colour to red in the app, hit Apply once, then Ctrl-C...
sudo chmod 644 /tmp/c_red.pcapng         # so your user can read it back
```

Make one capture per variation: `/tmp/c_red.pcapng`, `/tmp/c_green.pcapng`,
`/tmp/c_blue.pcapng`, `/tmp/c_red100.pcapng`, `/tmp/c_red50.pcapng`, ...

---

## 5. Isolate the writes

A "set setting" message is a USB **class control-OUT** transfer — a HID
`SET_REPORT` on the Feature channel. Its USB setup stage is:

```
bmRequestType 0x21   (host->device, class, interface)
bRequest      0x09   (SET_REPORT)
wValue        0x0306 (report type 0x03 = Feature, report id 0x06)
wIndex        0x0001 (interface 1)
wLength       0x0208 (520 bytes of payload)
```

So the tshark filter that pulls out exactly these writes is:

```
usb.bmRequestType==0x21 && usb.transfer_type==0x02
```

(`transfer_type==0x02` = control.) `extract_feature_writes.sh` uses this
filter to list the write frames, then prints each one's 520-byte payload:

```bash
./extract_feature_writes.sh /tmp/c_red.pcapng > red.txt
```

**The two-hex-block gotcha.** `tshark -x` prints *two* hex dumps per frame (the
raw frame, then a reassembled copy), each restarting at offset `0000`. If you
read both, the bytes double up and every offset is wrong. The script reads
**only the first block**, then skips the **64-byte usbmon header** to land on
the real 520-byte payload. (This is the bug that first made writes look like
~1047 bytes instead of 520.)

One "Apply" turns out to be **3 writes of 520 bytes** each (every one starts
with report id `0x06`).

---

## 6. Decode by differential capture

The core idea: **hold everything constant, change one variable, and diff.**
Bytes that change are that field; bytes that stay identical are structure.

`compare.sh` does exactly this — it extracts the same write from several
captures and prints only the rows that differ:

```bash
# Which bytes carry the colour? Compare write 3 across red/green/blue:
./compare.sh 3 /tmp/c_red.pcapng /tmp/c_green.pcapng /tmp/c_blue.pcapng

# Which byte carries brightness? Compare write 2 across brightness steps:
./compare.sh 2 /tmp/c_red100.pcapng /tmp/c_red50.pcapng /tmp/c_red10.pcapng
```

Rows that print = the field you just varied. Writes that print nothing = they
didn't change, so they're fixed framing. Repeat with carefully chosen pairs
(e.g. a pure purple to settle "is it an RGB triplet or a sliding window?") to
pin each field down and rule out wrong theories.

See `notes.ipynb` for the full decode walkthrough and the dead-ends that got
ruled out along the way. The fields that fell out of this process:

| Field          | Where                          | Encoding              |
|----------------|--------------------------------|-----------------------|
| Red/Green/Blue | write 3, offsets 29 / 30 / 31  | raw 0-255 per channel |
| Brightness     | write 2, offset 66             | level 1-4             |

---

## 7. Replay from our own code

Once the writes are known, `capture_to_c.sh` turns a capture straight into C
byte arrays you can send back verbatim with `hid_send_feature_report()`:

```bash
./capture_to_c.sh /tmp/c_red100.pcapng > include/aula/rgb_frames.h
```

That header carries `frame_1/2/3[520]`, a `frames[]`/`frame_lens[]` table, and
the field-offset `#define`s. The driver overwrites the colour/brightness bytes
in the captured frames and resends them.

**Pacing gotcha.** The three Feature writes must be sent a few milliseconds
apart (`usleep(3000)` between them). Back-to-back, the firmware stalls and
blanks the whole backlight until the next command or a keypress. The vendor app
paces its writes for the same reason.

---

## Troubleshooting checklist

| Symptom                                   | Cause / fix                                           |
|-------------------------------------------|-------------------------------------------------------|
| `usbmonN` shows but captures nothing      | Secure Boot on -> kernel lockdown. Disable it.        |
| No writes match the filter                | Wrong bus/interface. Re-check `lsusb`, use `usbmonN`. |
| Payloads look ~1047 bytes, not 520        | Reading both `tshark -x` hex blocks. Use block 1 only.|
| Writes count doesn't line up across caps  | You clicked Apply more than once. One Apply per cap.  |
| Whole backlight goes dark on replay       | Writes sent too fast. Add pacing between them.        |
| Can't read the `.pcapng` back as your user| `sudo chmod 644` it after capture.                    |
```
