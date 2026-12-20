

#include "aula/hid_device.h"
#include "aula/log.h"
#include "aula/rgb_frames.h" 
#include <string.h>
#include <unistd.h>

#define WRITE_GAP_US 80000  /* ~80ms between writes -- matches the vendor app's
                             * observed pacing (~60-90ms in the capture). 3ms was
                             * too tight: the firmware stalled/blanked on the first
                             * apply and only the second took. */

hid_device *hid_device_open(void){
    hid_device *handle = NULL;
    struct hid_device_info *devs, *cur;

    if (hid_init() < 0) {
        log_error("hid_init() failed\n");
        return NULL;
    }
    devs = hid_enumerate(AULA_VID, AULA_PID);
    for (cur = devs; cur; cur = cur->next) {
        if (cur->interface_number == 1 &&
            cur->usage_page == 0x01 &&
            cur->usage == 0x80) {
            log_opened(cur->path);
            handle = hid_open_path(cur->path);
            break;
        }
    }

    hid_free_enumeration(devs);

    if (!handle) {
        log_not_found();
        hid_exit();
        return NULL;
    }
    return handle;
}

int hid_device_apply(hid_device *handle,
                     unsigned char r, unsigned char g, unsigned char b,
                     unsigned char brightness)
{
    (void)handle; (void)r; (void)g; (void)b; (void)brightness;
    for (int k = 0; k < NUM_FRAMES; k++) {
        unsigned char buf[520];
        memcpy(buf, frames[k], frame_lens[k]); /* buf[0] is already 0x06 */

        if (k == 2) { /* write 3 carries colour */
            buf[OFF_R] = r;
            buf[OFF_G] = g;
            buf[OFF_B] = b;
        }
        if (k == 1 && brightness) { /* write 2 carries brightness */
            buf[OFF_BRIGHT] = brightness; /* 1..4 */
        }

        int n = hid_send_feature_report(handle, buf, frame_lens[k]);
        if (n < 0) {
            log_write(k, n, hid_error(handle));
            return -1;
        }
        log_write(k, n, NULL);
        usleep(WRITE_GAP_US); /* let the firmware digest before the next write */
    }

    return 0;
}

void hid_device_close(hid_device *handle)
{
    if (handle) {
        hid_close(handle);
        hid_exit();
    }
}
