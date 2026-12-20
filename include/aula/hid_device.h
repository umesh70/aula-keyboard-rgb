#ifndef HID_DEVICE_H
#define HID_DEVICE_H

#include <hidapi.h>

#define AULA_VID 0x258a
#define AULA_PID 0x010c
#define WRITE_GAP_US 3000

/* Open the vendor Feature interface. Returns a handle, or NULL if not found. */
hid_device *hid_device_open(void);

int hid_device_apply(hid_device *handle,
                     unsigned char r, unsigned char g, unsigned char b,
                     unsigned char brightness);

/* Close the handle and release hidapi. */
void hid_device_close(hid_device *handle);

#endif /* HID_DEVICE_H */
