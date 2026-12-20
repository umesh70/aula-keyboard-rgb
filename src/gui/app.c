#include <gtk/gtk.h>
#include "aula/hid_device.h"
#include "aula/color.h"
#include "aula/gui.h"

typedef struct {
    hid_device *kbd;
    GtkWidget  *red_scale;
    GtkWidget  *green_scale;
    GtkWidget  *blue_scale;
    GtkWidget  *hex_entry;
    GtkWidget  *bright_scale;
    GtkWidget  *preview;
    GtkWidget  *status;
    GtkWidget  *apply_btn;
    gboolean    syncing;
} App;

static void set_status(App *app, const char *msg)
{
    gtk_label_set_text(GTK_LABEL(app->status), msg);
}

static void get_rgb(App *app, unsigned char *red, unsigned char *green, unsigned char *blue)
{
    *red   = (unsigned char)gtk_range_get_value(GTK_RANGE(app->red_scale));
    *green = (unsigned char)gtk_range_get_value(GTK_RANGE(app->green_scale));
    *blue  = (unsigned char)gtk_range_get_value(GTK_RANGE(app->blue_scale));
}

static void update_hex(App *app)
{
    unsigned char red, green, blue;
    get_rgb(app, &red, &green, &blue);
    char buf[8];
    color_to_hex(red, green, blue, buf);
    gtk_editable_set_text(GTK_EDITABLE(app->hex_entry), buf);
}

static void set_rgb(App *app, unsigned char red, unsigned char green, unsigned char blue)
{
    app->syncing = TRUE;
    gtk_range_set_value(GTK_RANGE(app->red_scale), red);
    gtk_range_set_value(GTK_RANGE(app->green_scale), green);
    gtk_range_set_value(GTK_RANGE(app->blue_scale), blue);
    app->syncing = FALSE;
    update_hex(app);
    gtk_widget_queue_draw(app->preview);
}

static void refresh_connection(App *app)
{
    gtk_widget_set_sensitive(app->apply_btn, app->kbd != NULL);
    set_status(app, app->kbd ? "Ready." :
        "No keyboard found - plug in USB-C / check the udev rule.");
}

static void do_apply(App *app)
{
    if (!app->kbd) {
        set_status(app, "No keyboard found - plug in USB-C / check the udev rule.");
        return;
    }

    unsigned char red, green, blue;
    get_rgb(app, &red, &green, &blue);
    unsigned char bright = (unsigned char)gtk_range_get_value(GTK_RANGE(app->bright_scale));

    if (hid_device_apply(app->kbd, red, green, blue, bright) == 0) {
        char line[96];
        g_snprintf(line, sizeof line,
                   "Applied  R=%u G=%u B=%u  brightness=%u", red, green, blue, bright);
        set_status(app, line);
    } else {
        set_status(app, "Write failed.");
    }
}

static void on_rgb_changed(GtkRange *range, gpointer user)
{
    (void)range;
    App *app = user;
    if (app->syncing)
        return;
    update_hex(app);
    gtk_widget_queue_draw(app->preview);
}

static void on_bright_changed(GtkRange *range, gpointer user)
{
    (void)range;
    App *app = user;
    gtk_widget_queue_draw(app->preview);
}

static void on_hex_activate(GtkEntry *entry, gpointer user)
{
    App *app = user;
    unsigned char red, green, blue;
    const char *txt = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (color_parse_hex(txt, &red, &green, &blue))
        set_rgb(app, red, green, blue);
    else
        set_status(app, "Invalid hex - use #RRGGBB.");
}

static void on_preset_clicked(GtkButton *btn, gpointer user)
{
    App *app = user;
    guint rgb = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(btn), "rgb"));
    set_rgb(app, (rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff);
}

static void on_apply_clicked(GtkButton *btn, gpointer user)
{
    (void)btn;
    do_apply(user);
}

static void on_reconnect_clicked(GtkButton *btn, gpointer user)
{
    (void)btn;
    App *app = user;

    if (app->kbd) {
        hid_device_close(app->kbd);
        app->kbd = NULL;
    }
    app->kbd = hid_device_open();

    gtk_widget_set_sensitive(app->apply_btn, app->kbd != NULL);
    set_status(app, app->kbd ? "Keyboard connected."
        : "Still not found - wired mode? try sudo or the udev rule.");
}

static void preview_draw(GtkDrawingArea *area, cairo_t *cr,
                         int w, int h, gpointer user)
{
    (void)area;
    App *app = user;

    unsigned char red, green, blue;
    get_rgb(app, &red, &green, &blue);
    double dim = gtk_range_get_value(GTK_RANGE(app->bright_scale)) / 4.0;

    double radius = 10.0, deg = G_PI / 180.0;
    double x = 1, y = 1, rw = w - 2, rh = h - 2;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + rw - radius, y + radius,      radius, -90 * deg,   0 * deg);
    cairo_arc(cr, x + rw - radius, y + rh - radius, radius,   0 * deg,  90 * deg);
    cairo_arc(cr, x + radius,      y + rh - radius, radius,  90 * deg, 180 * deg);
    cairo_arc(cr, x + radius,      y + radius,      radius, 180 * deg, 270 * deg);
    cairo_close_path(cr);

    cairo_set_source_rgb(cr, red / 255.0 * dim, green / 255.0 * dim, blue / 255.0 * dim);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.25);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);
}

static GtkWidget *add_channel(App *app, GtkWidget *parent, const char *label)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *lbl = gtk_label_new(label);
    gtk_widget_set_size_request(lbl, 18, -1);

    GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 255, 1);
    gtk_scale_set_digits(GTK_SCALE(scale), 0);
    gtk_scale_set_draw_value(GTK_SCALE(scale), TRUE);
    gtk_widget_set_hexpand(scale, TRUE);
    g_signal_connect(scale, "value-changed", G_CALLBACK(on_rgb_changed), app);

    gtk_box_append(GTK_BOX(row), lbl);
    gtk_box_append(GTK_BOX(row), scale);
    gtk_box_append(GTK_BOX(parent), row);
    return scale;
}

static void add_preset(GtkWidget *flow, App *app, const char *name, guint rgb)
{
    GtkWidget *button = gtk_button_new_with_label(name);
    g_object_set_data(G_OBJECT(button), "rgb", GUINT_TO_POINTER(rgb));
    g_signal_connect(button, "clicked", G_CALLBACK(on_preset_clicked), app);
    gtk_flow_box_append(GTK_FLOW_BOX(flow), button);
}

static void build_header(App *app, GtkWidget *win)
{
    GtkWidget *header = gtk_header_bar_new();
    gtk_window_set_titlebar(GTK_WINDOW(win), header);

    GtkWidget *reconnect = gtk_button_new_with_label("Reconnect");
    g_signal_connect(reconnect, "clicked", G_CALLBACK(on_reconnect_clicked), app);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), reconnect);
}

static GtkWidget *build_content_box(GtkWidget *win)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(box, 16);
    gtk_widget_set_margin_bottom(box, 16);
    gtk_widget_set_margin_start(box, 16);
    gtk_widget_set_margin_end(box, 16);
    gtk_window_set_child(GTK_WINDOW(win), box);
    return box;
}

static void build_preview(App *app, GtkWidget *box)
{
    app->preview = gtk_drawing_area_new();
    gtk_widget_set_size_request(app->preview, -1, 96);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(app->preview),
                                   preview_draw, app, NULL);
    gtk_box_append(GTK_BOX(box), app->preview);
}

static void build_rgb_sliders(App *app, GtkWidget *box)
{
    app->red_scale   = add_channel(app, box, "R");
    app->green_scale = add_channel(app, box, "G");
    app->blue_scale  = add_channel(app, box, "B");
}

static void build_hex_row(App *app, GtkWidget *box)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(row), gtk_label_new("Hex"));

    app->hex_entry = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(app->hex_entry), 7);
    gtk_editable_set_width_chars(GTK_EDITABLE(app->hex_entry), 8);
    g_signal_connect(app->hex_entry, "activate", G_CALLBACK(on_hex_activate), app);
    gtk_box_append(GTK_BOX(row), app->hex_entry);

    gtk_box_append(GTK_BOX(box), row);
}

static void build_presets(App *app, GtkWidget *box)
{
    GtkWidget *flow = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), 7);
    gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(flow), TRUE);

    add_preset(flow, app, "Red",     0xff0000);
    add_preset(flow, app, "Green",   0x00ff00);
    add_preset(flow, app, "Blue",    0x0000ff);
    add_preset(flow, app, "Cyan",    0x00ffff);
    add_preset(flow, app, "Magenta", 0xff00ff);
    add_preset(flow, app, "White",   0xffffff);
    add_preset(flow, app, "Off",     0x000000);

    gtk_box_append(GTK_BOX(box), flow);
}

static void build_brightness(App *app, GtkWidget *box)
{
    gtk_box_append(GTK_BOX(box), gtk_label_new("Brightness"));

    app->bright_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 1, 4, 1);
    gtk_scale_set_digits(GTK_SCALE(app->bright_scale), 0);
    gtk_scale_set_draw_value(GTK_SCALE(app->bright_scale), TRUE);
    for (int i = 1; i <= 4; i++)
        gtk_scale_add_mark(GTK_SCALE(app->bright_scale), i, GTK_POS_BOTTOM, NULL);
    gtk_range_set_value(GTK_RANGE(app->bright_scale), 4);
    g_signal_connect(app->bright_scale, "value-changed",
                     G_CALLBACK(on_bright_changed), app);

    gtk_box_append(GTK_BOX(box), app->bright_scale);
}

static void build_apply(App *app, GtkWidget *box)
{
    app->apply_btn = gtk_button_new_with_label("Apply");
    gtk_widget_add_css_class(app->apply_btn, "suggested-action");
    g_signal_connect(app->apply_btn, "clicked", G_CALLBACK(on_apply_clicked), app);
    gtk_box_append(GTK_BOX(box), app->apply_btn);
}

static void build_status(App *app, GtkWidget *box)
{
    app->status = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(app->status), 0.0);
    gtk_label_set_wrap(GTK_LABEL(app->status), TRUE);
    gtk_box_append(GTK_BOX(box), app->status);
}

static void on_activate(GtkApplication *gapp, gpointer user)
{
    App *app = user;
    app->kbd = hid_device_open();

    GtkWidget *win = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(win), "AULA F87 RGB");
    gtk_window_set_default_size(GTK_WINDOW(win), 400, 560);
    build_header(app, win);

    GtkWidget *box = build_content_box(win);
    build_preview(app, box);
    build_rgb_sliders(app, box);
    build_hex_row(app, box);
    build_presets(app, box);
    build_brightness(app, box);
    build_apply(app, box);
    build_status(app, box);

    set_rgb(app, 0xff, 0x00, 0x00);
    refresh_connection(app);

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
