// ui.h
#ifndef UI_H
#define UI_H

#include <gtk/gtk.h>

typedef struct {
    GtkWidget *label;
    char *text;
} LabelUpdateData;

void apply_css_to_label(GtkWidget *label, const char *color); // Non-static for use in main.c
void recalculate_distances(void);
void on_update_settings(GtkWidget *widget, gpointer data);
void on_mode_toggled(GtkWidget *widget, gpointer data);
gboolean update_age(gpointer user_data);
void on_prev(GtkWidget *widget, gpointer data);
void on_next(GtkWidget *widget, gpointer data);
gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data);
void on_destroy(GtkWidget *widget, gpointer data);
void update_display(void);
void on_unheard(GtkWidget *widget, gpointer data);
void on_heard(GtkWidget *widget, gpointer data);
void on_worked(GtkWidget *widget, gpointer data);
void on_toggle_config(GtkWidget *widget, gpointer data);

#endif
