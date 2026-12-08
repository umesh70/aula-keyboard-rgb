/* app.c -- GTK4 front-end for the AULA F87 RGB driver (skeleton)
 *
 * Build (once libgtk-4-dev is installed):
 *   gcc -Wall -Iinclude src/gui/app.c src/hid/hid_device.c -o aula_ui \
 *       $(pkg-config --cflags --libs gtk4 hidapi-hidraw)
 *
 * The framework glue (GtkApplication, window, cleanup) is wired up; the
 * widgets and callbacks are left for you -- see the TODO markers.
 */

#include <gtk/gtk.h>
#include "aula/hid_device.h"

/* App state: the keyboard handle plus the widgets you'll read on "Apply". */
typedef struct {
    hid_device *kbd;        /* NULL if the keyboard wasn't found */
    /* TODO: GtkWidget *color_btn;    -- GtkColorDialogButton          */
    /* TODO: GtkWidget *bright_scale; -- GtkScale, range 1..4          */
    /* TODO: GtkWidget *preview;      -- GtkDrawingArea (colour swatch) */
    /* TODO: GtkWidget *status;       -- GtkLabel feedback line         */
} App;

/* Read the picker + brightness, convert to bytes, call hid_device_apply().
 * TODO:
 *   - pull GdkRGBA from the colour button, scale each channel * 255
 *   - read the brightness scale (1..4)
 *   - if (!app->kbd) report "no keyboard" and bail
 *   - call hid_device_apply(); update the status label with the result     */
static void do_apply(App *app) { (void)app; }

/* TODO: signal callbacks --
 *   - colour "notify::rgba"      -> redraw preview (+ apply if live)
 *   - brightness "value-changed" -> redraw preview (+ apply if live)
 *   - apply button "clicked"     -> do_apply()
 *   - preview draw func          -> fill rect with current colour          */

static void on_activate(GtkApplication *gapp, gpointer user)
{
    App *app = user;
    app->kbd = hid_device_open();   /* ok if NULL -- report it in the status */

    GtkWidget *win = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(win), "AULA F87 RGB");
    gtk_window_set_default_size(GTK_WINDOW(win), 360, 420);

    /* TODO: build a vertical GtkBox (gtk_box_new) and append:
     *   - preview swatch   (gtk_drawing_area_new + set_draw_func)
     *   - colour picker    (gtk_color_dialog_new -> gtk_color_dialog_button_new)
     *   - brightness scale (gtk_scale_new_with_range(..., 1, 4, 1))
     *   - Apply button     (gtk_button_new_with_label, connect "clicked")
     *   - status label     (gtk_label_new)
     * then gtk_window_set_child(GTK_WINDOW(win), box).
     * Connect the signals above once every widget exists.                   */

    gtk_window_present(GTK_WINDOW(win));
}

static void on_shutdown(GApplication *gapp, gpointer user)
{
    (void)gapp;
    App *app = user;
    hid_device_close(app->kbd);
}

int main(int argc, char **argv)
{
    App app = {0};

    GtkApplication *gapp =
        gtk_application_new("org.aula.f87rgb", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gapp, "activate", G_CALLBACK(on_activate), &app);
    g_signal_connect(gapp, "shutdown", G_CALLBACK(on_shutdown), &app);

    int rc = g_application_run(G_APPLICATION(gapp), argc, argv);

    g_object_unref(gapp);
    return rc;
}
