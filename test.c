#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <unistd.h>
#include <hidapi.h>
#include <string.h>
#include "aula/rgb_frames.h"

#define WRITE_GAP_US 3000   /* pace feature writes so the firmware keeps up */

/* ---- all user-facing output lives here ----------------------------------- *
 * Keeping every printf/fprintf in one place keeps the logic functions
 * (rgb_apply, main) free of I/O and easy to read.                            */
static void log_opened(const char *path)
{
    printf("Opening vendor interface: %s\n", path);
}
static void log_not_found(void)
{
    fprintf(stderr, "Keyboard vendor interface not found "
                    "(is it plugged in? udev rule applied?)\n");
}
static void log_mode_color(unsigned char r, unsigned char g,
                           unsigned char b, unsigned char br)
{
    printf("Setting colour R=%u G=%u B=%u brightness=%u\n", r, g, b, br);
}
static void log_mode_replay(void)
{
    printf("Replaying captured RED verbatim\n");
}
static void log_write(int k, int n, const wchar_t *err)   /* n<0 = failure */
{
    if (n < 0)
        fprintf(stderr, "  write %d FAILED: %ls\n", k + 1, err ? err : L"");
    else
        printf("  write %d sent: %d bytes\n", k + 1, n);
}
static void log_result(int rc)
{
    printf(rc == 0 ? "OK\n" : "FAILED\n");
}

/* ---descriptor parser (kept from before) --------------------------- */
void parse_report_descriptor(unsigned char *buf, int len)
{
    unsigned int cur_page  = 0;   // last Usage Page seen
    unsigned int cur_usage = 0;   // last Usage seen

    printf("\nReport ID map:\n");

    int i = 0;
    while (i < len) {
        unsigned char prefix = buf[i];

        int size_code = prefix & 0x03;                 // bottom 2 bits = length
        int data_len  = (size_code == 3) ? 4 : size_code;
        int tag       = prefix & 0xFC;                 // top 6 bits = identity

        unsigned int value = 0;
        for (int k = 0; k < data_len; k++)
            value |= (unsigned int)buf[i + 1 + k] << (8 * k);

        if (tag == 0x04)                               // Usage Page (Global)
            cur_page = value;
        else if (tag == 0x08)                          // Usage (Local)
            cur_usage = value;
        else if (tag == 0x84)                          // Report ID (Global)
            printf("  Report ID %u -> usage_page %04x, usage %04x\n",
                   value, cur_page, cur_usage);

        i += 1 + data_len;
    }
}

/* ---- the RGB driver ------------------------------------------------------ *
 * Sends the captured 3-write sequence. If set_color != 0, overrides the
 * red/green/blue bytes (write 3, offsets 29/30/31) and the brightness level
 * (write 2, offset 66) that we reverse-engineered by differential capture.
 * Each write already begins with 0x06 (the vendor Feature report ID).        */
static int rgb_apply(hid_device *handle,
                     int set_color,
                     unsigned char r, unsigned char g, unsigned char b,
                     unsigned char brightness)
{
    unsigned char buf[520];

    for (int k = 0; k < NUM_FRAMES; k++) {
        memcpy(buf, frames[k], frame_lens[k]);        /* buf[0] is already 0x06 */

        if (set_color) {
            if (k == 2) {                             /* write 3 carries colour */
                buf[OFF_R] = r;
                buf[OFF_G] = g;
                buf[OFF_B] = b;
            }
            if (k == 1 && brightness) {               /* write 2 carries brightness */
                buf[OFF_BRIGHT] = brightness;         /* 1..4 */
            }
        }

        int n = hid_send_feature_report(handle, buf, frame_lens[k]);
        if (n < 0) {
            log_write(k, n, hid_error(handle));
            return -1;
        }
        log_write(k, n, NULL);
        usleep(WRITE_GAP_US);   /* let the firmware digest before the next write */
    }
    return 0;
}

/* ---- open the vendor interface and drive it ------------------------------ */
int main(int argc, char **argv)
{
    hid_device *handle = NULL;
    struct hid_device_info *devs, *cur;

    if (hid_init() != 0) {
        fprintf(stderr, "hid_init failed\n");
        return 1;
    }

    /* Interface 1 holds all 7 report IDs incl. the vendor Feature channel.
     * Any of its collections opens the same hidraw node; we match the
     * System-Control collection (usage_page 0x01, usage 0x80) like before. */
    devs = hid_enumerate(0x258a, 0x010c);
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
        return 1;
    }

    /* Usage:
     *   ./test                 -> replay captured RED verbatim
     *   ./test R G B [bright]   -> set your own colour (0-255 each, bright 1-4) */
    int rc;
    if (argc >= 4) {
        unsigned char r = (unsigned char)strtol(argv[1], NULL, 0);
        unsigned char g = (unsigned char)strtol(argv[2], NULL, 0);
        unsigned char b = (unsigned char)strtol(argv[3], NULL, 0);
        unsigned char br = (argc >= 5) ? (unsigned char)strtol(argv[4], NULL, 0) : 0;
        log_mode_color(r, g, b, br);
        rc = rgb_apply(handle, 1, r, g, b, br);
    } else {
        log_mode_replay();
        rc = rgb_apply(handle, 0, 0, 0, 0, 0);
    }

    log_result(rc);

    hid_close(handle);
    hid_exit();
    return rc == 0 ? 0 : 1;  
}
    