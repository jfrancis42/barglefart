#ifndef UTILS_H
#define UTILS_H

#include <stddef.h> // For size_t
#include "types.h"
#include <gtk/gtk.h> // Add for GtkComboBoxText

char **get_serial_ports(int *num_ports);
size_t write_cb(char *ptr, size_t size, size_t nmemb, void *userdata);
void calculate_bearing_distance(double user_lat, double user_lon, double spot_lat, double spot_lon, double *distance, double *bearing);
int compare_generic_by_age(const void *a, const void *b);
void set_combo_box_text_active(GtkComboBoxText *combo, const char *text);

#endif
