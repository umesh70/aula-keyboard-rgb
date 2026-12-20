/* app.c -- GTK4 front-end for the AULA F87 RGB driver.
 *
 * UI: a live colour swatch, GTK's native colour picker, a 1-4 brightness
 * slider, and an Apply button. All keyboard talk is in hid_device.c; this
 * file is UI + glue only.
 *
 * Built by CMake (target: aula_ui) from app.c + hid_device.c + log.c.
 */

#include <gtk/gtk.h>
#include "aula/hid_device.h"
#include "aula/gui.h"

typedef struct {
    hid_device *kbd;          /* NULL if the keyboard wasn't found      */
    GtkWidget  *color_btn;    /* GtkColorDialogButton                   */
    GtkWidget  *bright_scale; /* GtkScale, 1-4                          */
    GtkWidget  *preview;      /* GtkDrawingArea showing the chosen tint */
    GtkWidget  *status;       /* GtkLabel feedback line                 */
    GtkWidget  *apply_btn;
} App;

/* ---- helpers ------------------------------------------------------------- */

/* Read the picker + brightness and convert to the bytes the keyboard wants. */
static void current_values(App *app,
                           unsigned char *r, unsigned char *g,
                           unsigned char *b, unsigned char *bright)
{
    const GdkRGBA *c =
        gtk_color_dialog_button_get_rgba(GTK_COLOR_DIALOG_BUTTON(app->color_btn));
    GdkRGBA rgba = c ? *c : (GdkRGBA){0, 0, 0, 1};

    *r = (unsigned char)(rgba.red   * 255.0 + 0.5);
    *g = (unsigned char)(rgba.green * 255.0 + 0.5);
    *b = (unsigned char)(rgba.blue  * 255.0 + 0.5);
    *bright = (unsigned char)gtk_range_get_value(GTK_RANGE(app->bright_scale));
}

static void set_status(App *app, const char *msg)
{
    gtk_label_set_text(GTK_LABEL(app->status), msg);
}

/* Push the current selection to the keyboard. */
static void do_apply(App *app)
{
    if (!app->kbd) {
        set_status(app, "No keyboard found - plug in USB-C / check the udev rule.");
        return;
    }

    unsigned char r, g, b, bright;
    current_values(app, &r, &g, &b, &bright);

    if (hid_device_apply(app->kbd, r, g, b, bright) == 0) {
        char line[96];
        g_snprintf(line, sizeof line,
                   "Applied  R=%u G=%u B=%u  brightness=%u", r, g, b, bright);
        set_status(app, line);
    } else {
        set_status(app, "Write failed.");
    }
}

/* ---- signal callbacks ---------------------------------------------------- */

/* Colour or brightness changed: refresh the preview swatch (nothing is sent
 * to the keyboard until the user clicks Apply). */
static void on_changed(GObject *src, GParamSpec *p, gpointer user)
{
    (void)src; (void)p;
    App *app = user;
    gtk_widget_queue_draw(app->preview);
}

/* GtkScale fires "value-changed" with a different signature; adapt it. */
static void on_bright_changed(GtkRange *range, gpointer user)
{
    (void)range;
    on_changed(NULL, NULL, user);
}

static void on_apply_clicked(GtkButton *btn, gpointer user)
{
    (void)btn;
    do_apply(user);
}

/* Fill the preview rectangle with the chosen colour, dimmed by brightness. */
static void preview_draw(GtkDrawingArea *area, cairo_t *cr,
                         int w, int h, gpointer user)
{
    (void)area;
    App *app = user;

    const GdkRGBA *c =
        gtk_color_dialog_button_get_rgba(GTK_COLOR_DIALOG_BUTTON(app->color_btn));
    GdkRGBA rgba = c ? *c : (GdkRGBA){0, 0, 0, 1};

    double dim = gtk_range_get_value(GTK_RANGE(app->bright_scale)) / 4.0;
    cairo_set_source_rgb(cr, rgba.red * dim, rgba.green * dim, rgba.blue * dim);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);
}

/* ---- window construction ------------------------------------------------- */

static void on_activate(GtkApplication *gapp, gpointer user)
{
    App *app = user;
    app->kbd = hid_device_open();   /* ok if NULL -- reported in the status */

    GtkWidget *win = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(win), "AULA F87 RGB");
    gtk_window_set_default_size(GTK_WINDOW(win), 360, 420);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(box, 16);
    gtk_widget_set_margin_bottom(box, 16);
    gtk_widget_set_margin_start(box, 16);
    gtk_widget_set_margin_end(box, 16);
    gtk_window_set_child(GTK_WINDOW(win), box);

    /* preview swatch */
    app->preview = gtk_drawing_area_new();
    gtk_widget_set_size_request(app->preview, -1, 80);
    gtk_box_append(GTK_BOX(box), app->preview);

    /* colour picker (opens GTK's native colour wheel) */
    GtkColorDialog *dialog = gtk_color_dialog_new();
    app->color_btn = gtk_color_dialog_button_new(dialog); /* takes the ref */
    GdkRGBA start = {1.0, 0.0, 0.0, 1.0};                 /* default: red  */
    gtk_color_dialog_button_set_rgba(GTK_COLOR_DIALOG_BUTTON(app->color_btn),
                                     &start);
    gtk_box_append(GTK_BOX(box), app->color_btn);

    /* brightness 1-4 */
    gtk_box_append(GTK_BOX(box), gtk_label_new("Brightness"));
    app->bright_scale =
        gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 1, 4, 1);
    gtk_scale_set_digits(GTK_SCALE(app->bright_scale), 0);
    gtk_scale_set_draw_value(GTK_SCALE(app->bright_scale), TRUE);
    for (int i = 1; i <= 4; i++)
        gtk_scale_add_mark(GTK_SCALE(app->bright_scale), i, GTK_POS_BOTTOM, NULL);
    gtk_range_set_value(GTK_RANGE(app->bright_scale), 4);
    gtk_box_append(GTK_BOX(box), app->bright_scale);

    /* apply button */
    app->apply_btn = gtk_button_new_with_label("Apply");
    gtk_box_append(GTK_BOX(box), app->apply_btn);

    /* status line */
    app->status = gtk_label_new(app->kbd ? "Ready." :
        "No keyboard found - plug in USB-C / check the udev rule.");
    gtk_label_set_xalign(GTK_LABEL(app->status), 0.0);
    gtk_label_set_wrap(GTK_LABEL(app->status), TRUE);
    gtk_box_append(GTK_BOX(box), app->status);

    /* wire everything up now that all widgets exist */
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(app->preview),
                                   preview_draw, app, NULL);
    g_signal_connect(app->color_btn, "notify::rgba",
                     G_CALLBACK(on_changed), app);
    g_signal_connect(app->bright_scale, "value-changed",
                     G_CALLBACK(on_bright_changed), app);
    g_signal_connect(app->apply_btn, "clicked",
                     G_CALLBACK(on_apply_clicked), app);

    gtk_widget_set_sensitive(app->apply_btn, app->kbd != NULL);

    gtk_window_present(GTK_WINDOW(win));
}

static void on_shutdown(GApplication *gapp, gpointer user)
{
    (void)gapp;
    App *app = user;
    hid_device_close(app->kbd);
}

int gui_run(int argc, char **argv)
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
