/* hid_device.c -- AULA F87 vendor HID driver (implementation)
 *
 * Fill in the three functions below. The captured 520-byte frames and the
 * field-offset defines (OFF_R / OFF_G / OFF_B / OFF_BRIGHT, NUM_FRAMES,
 * frames[], frame_lens[]) live in include/aula/rgb_frames.h.
 */

#include "aula/hid_device.h"
/* #include "aula/rgb_frames.h" */
#include <string.h>
#include <unistd.h>

#define WRITE_GAP_US 3000   /* pacing between writes -- see header note */

hid_device *hid_device_open(void)
{
    /* TODO:
     *   1. hid_init()
     *   2. devs = hid_enumerate(AULA_VID, AULA_PID)
     *   3. walk devs; pick the node where
     *        interface_number == 1 && usage_page == 0x01 && usage == 0x80
     *   4. hid_open_path(cur->path)
     *   5. hid_free_enumeration(devs)
     *   6. if nothing opened, hid_exit() and return NULL
     */
    return NULL;
}

int hid_device_apply(hid_device *handle,
                     unsigned char r, unsigned char g, unsigned char b,
                     unsigned char brightness)
{
    (void)handle; (void)r; (void)g; (void)b; (void)brightness;

    /* TODO: for k = 0 .. NUM_FRAMES-1:
     *   - memcpy frames[k] into a 520-byte buf (buf[0] is already 0x06)
     *   - k == 2 (write 3): buf[OFF_R]=r; buf[OFF_G]=g; buf[OFF_B]=b;
     *   - k == 1 (write 2): if (brightness) buf[OFF_BRIGHT] = brightness;
     *   - hid_send_feature_report(handle, buf, frame_lens[k])  (-1 => fail)
     *   - usleep(WRITE_GAP_US)   <-- do NOT skip, or the backlight blanks
     */
    return -1;
}

void hid_device_close(hid_device *handle)
{
    (void)handle;
    /* TODO: hid_close(handle); hid_exit(); */
}
