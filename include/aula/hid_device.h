#ifndef HID_DEVICE_H
#define HID_DEVICE_H

#include <hidapi.h>

/* ------------------------------------------------------------------ *
 *  AULA F87 vendor HID driver -- interface
 *
 *  Protocol (already decoded -- see notes.ipynb):
 *    - one "apply"  = 3 SET_FEATURE writes of 520 bytes (buf[0] = 0x06)
 *    - colour       -> write 3, offsets 29 (R) / 30 (G) / 31 (B), 0-255
 *    - brightness   -> write 2, offset 66, level 1-4
 *    - writes MUST be paced (~3 ms) or the firmware blanks the backlight
 * ------------------------------------------------------------------ */

#define AULA_VID 0x258a
#define AULA_PID 0x010c

/* Open the vendor Feature interface. Returns a handle, or NULL if not found. */
hid_device *hid_device_open(void);

/* Push one colour + brightness apply.
 *   r, g, b    0-255 per channel
 *   brightness 1-4 (0 = leave captured level untouched)
 * Returns 0 on success, -1 on a write failure. */
int hid_device_apply(hid_device *handle,
                     unsigned char r, unsigned char g, unsigned char b,
                     unsigned char brightness);

/* Close the handle and release hidapi. */
void hid_device_close(hid_device *handle);

#endif /* HID_DEVICE_H */
