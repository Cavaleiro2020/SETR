#include <gtk/gtk.h>

gdouble circle_x = 300.0;
gdouble circle_y = 300.0;

static gboolean on_draw_event(GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    guint width, height;
    gchar *text;

    width = gtk_widget_get_allocated_width(widget);
    height = gtk_widget_get_allocated_height(widget);

    // Set the source color to black for the background
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    // Set the source color to green for the border
    cairo_set_source_rgb(cr, 0, 1, 0); // RGB for green is (0, 1, 0)
    cairo_rectangle(cr, 0, 0, 600, 600); // Draw a rectangle for the border
    cairo_stroke(cr); // Stroke the rectangle to make it a border

    // Set the source color to green for the circle
    cairo_set_source_rgb(cr, 0, 1, 0); // RGB for green is (0, 1, 0)
    cairo_arc(cr, circle_x, circle_y, MIN(width, height) / 10.0, 0, 2 * G_PI); // Use circle_x and circle_y for the circle's position

    // Stroke the circle instead of filling it to make it hollow
    cairo_stroke(cr);

    // Set the source color to white for the text
    cairo_set_source_rgb(cr, 1, 1, 1); // RGB for white is (1, 1, 1)

    // Create the text string
    text = g_strdup_printf("x: %.2f, y: %.2f", circle_x, circle_y);

    // Draw the text at the top right of the window
    cairo_move_to(cr, width - 100, 20);
    cairo_show_text(cr, text);

    g_free(text);

    return FALSE;
}

static gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
    switch (event->keyval) {
        case GDK_KEY_Up:
            if (circle_y - 10 >= 60) {
                circle_y -= 10;
            }
            break;
        case GDK_KEY_Down:
            if (circle_y + 10 <= 540) {
                circle_y += 10;
            }
            break;
        case GDK_KEY_Left:
            if (circle_x - 10 >= 60) {
                circle_x -= 10;
            }
            break;
        case GDK_KEY_Right:
            if (circle_x + 10 <= 540) {
                circle_x += 10;
            }
            break;
        default:
            return FALSE; // If we don't handle a key, return FALSE to indicate the event was not handled
    }

    gtk_widget_queue_draw(widget); // Redraw the widget

    return TRUE; // We handled the event so we return TRUE
}

int main(int argc, char *argv[]) {
    GtkWidget *window;
    GtkWidget *darea;

    gtk_init(&argc, &argv);

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    darea = gtk_drawing_area_new();
    gtk_container_add(GTK_CONTAINER(window), darea);

    g_signal_connect(G_OBJECT(darea), "draw", G_CALLBACK(on_draw_event), NULL); 
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);  
    g_signal_connect(window, "key-press-event", G_CALLBACK(on_key_press), NULL); // Add a key press event handler

    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    gtk_window_set_default_size(GTK_WINDOW(window), 720, 600); // Set the window size to 700px by 600px
    gtk_window_set_title(GTK_WINDOW(window), "GTK window with a circle");

    gtk_widget_show_all(window);

    gtk_main();

    return 0;
}