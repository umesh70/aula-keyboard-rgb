/* main.c -- entry point for the AULA F87 RGB GUI.
 *
 * Deliberately tiny: it only hands control to gui_run() so the GUI module
 * (app.c) stays free of a main(), the same way hid_device.c and log.c are. */

#include "aula/gui.h"

int main(int argc, char **argv)
{
    return gui_run(argc, argv);
}
