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
    while (it_cur){
        printf("Device found:\n");
        printf("  Path: %s\n", it_cur->path);
        printf("  Vendor ID: %04hx\n", it_cur->vendor_id);
        printf("  Product ID: %04hx\n", it_cur->product_id);
        printf("  Serial Number: %ls\n", it_cur->serial_number);
        printf("  Release Number: %04hx\n", it_cur->release_number);
        printf("  Manufacturer String: %ls\n", it_cur->manufacturer_string);
        printf("  Product String: %ls\n", it_cur->product_string);
        printf("  Usage Page: %04hx\n", it_cur->usage_page);
        printf("  Usage: %04hx\n", it_cur->usage);
        printf("  Interface Number: %d\n", it_cur->interface_number);
        printf("  Bus Type: %d\n", it_cur->bus_type);
        printf("  Interface Number: %d\n", it_cur->interface_number);
        printf("\n");
        
        it_cur = it_cur->next;
    }

    while (cur) {
        if (cur->interface_number == 0 &&
            cur->usage_page == 0x01 &&
            cur->usage == 0x06) {

            printf("Opening keyboard interface:\n");
            printf("  Path: %s\n", cur->path);

            handle = hid_open_path(cur->path);
            break;
        }
        cur = cur->next;
    }

    hid_free_enumeration(devs);

    if (!handle) {
        printf("Keyboard interface not found\n");
        return 1;
    }

    unsigned char buf[8];
    while (1) {
        int res = hid_read(handle, buf, sizeof(buf));
        if (res > 0) {
            printf("Report: ");
            for (int i = 0; i < res; i++)
                printf("%02x ", buf[i]);
            printf("\n");
        }
    }

    hid_close(handle);
    hid_exit();
    return 0;
}
