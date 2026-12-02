#include <stdio.h>
#include <hidapi.h>


// Reference: https://libusb.info/hidapi/group__API.html#ga2224269e8cd7c789f9fd4864a73f8c95
int main(void)
{
    hid_device *handle = NULL;
    struct hid_device_info *devs, *cur;

    hid_init();

    devs = hid_enumerate(0x258a, 0x010c);
    cur = devs;
    struct hid_device_info *it_cur = devs;
    // while (it_cur){
    //     printf("Device found:\n");
    //     printf("  Path: %s\n", it_cur->path);
    //     printf("  Vendor ID: %04hx\n", it_cur->vendor_id);
    //     printf("  Product ID: %04hx\n", it_cur->product_id);
    //     printf("  Serial Number: %ls\n", it_cur->serial_number);
    //     printf("  Release Number: %04hx\n", it_cur->release_number);
    //     printf("  Manufacturer String: %ls\n", it_cur->manufacturer_string);
    //     printf("  Product String: %ls\n", it_cur->product_string);
    //     printf("  Usage Page: %04hx\n", it_cur->usage_page);
    //     printf("  Usage: %04hx\n", it_cur->usage);
    //     printf("  Interface Number: %d\n", it_cur->interface_number);
    //     printf("  Bus Type: %d\n", it_cur->bus_type);
    //     printf("  Interface Number: %d\n", it_cur->interface_number);
    //     printf("\n");

    //     it_cur = it_cur->next;
    // }

    // get hid report descriptor
    unsigned char buf[HID_API_MAX_REPORT_DESCRIPTOR_SIZE];
    while (cur) {
        if (cur->interface_number == 1 &&
            cur->usage_page == 0x01 &&
            cur->usage == 0x80) {

            printf("Opening keyboard interface:\n");
            printf("  Path: %s\n", cur->path);

            handle = hid_open_path(cur->path);
            int len = hid_get_report_descriptor(handle, buf, sizeof(buf));
            if (len < 0) {
                printf("Failed to get report descriptor\n");
                return 1;
            }
            printf("Report descriptor (%d bytes):\n", len);
                    
            for (int i = 0; i < len; i++) {
                printf("%02x ", buf[i]);

            }
            break;
        }
            
        cur = cur->next;
    }

    hid_free_enumeration(devs);

    if (!handle) {
        printf("Keyboard interface not found\n");
        return 1;
    }

    // unsigned char buf[64];                 // CHANGE 1: was buf[8]; too small for
                                           // interface-1 reports (NKRO is 16 bytes)
    // while (1) {
    //     int res = hid_read(handle, buf, sizeof(buf));
    //     if (res > 0) {
    //     // CHANGE 2: on interface 1, byte 0 is the Report ID; the rest is payload
    //         printf("Report ID: %02x | payload:", buf[0]);
    //         for (int i = 1; i < res; i++)
    //             printf(" %02x", buf[i]);                     
    //         printf("\n");
    //     }
    // }

    hid_close(handle);
    hid_exit();
    return 0;
}
