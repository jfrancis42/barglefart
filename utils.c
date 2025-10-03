// utils.c

#include "utils.h"
#include "types.h"
#include <stdlib.h>
#include <string.h>
#include <glob.h>
#include <math.h>
#include <gtk/gtk.h>

char **get_serial_ports(int *num_ports) {
    glob_t glob_result;
    char **ports = NULL;
    *num_ports = 0;

    // Search for common serial port patterns
    if (glob("/dev/ttyUSB*", GLOB_NOSORT, NULL, &glob_result) == 0) {
        *num_ports = glob_result.gl_pathc;
        ports = malloc((*num_ports + 1) * sizeof(char *)); // +1 for default
        if (ports) {
            for (size_t i = 0; i < glob_result.gl_pathc; i++) {
                ports[i] = strdup(glob_result.gl_pathv[i]);
            }
            // Add default port
            ports[*num_ports] = strdup("/dev/ttyUSB0");
            (*num_ports)++;
        }
    }
    globfree(&glob_result);

    // Add ttyACM* ports
    if (glob("/dev/ttyACM*", GLOB_NOSORT | GLOB_APPEND, NULL, &glob_result) == 0) {
        char **new_ports = realloc(ports, (*num_ports + glob_result.gl_pathc) * sizeof(char *));
        if (new_ports) {
            ports = new_ports;
            for (size_t i = 0; i < glob_result.gl_pathc; i++) {
                ports[*num_ports] = strdup(glob_result.gl_pathv[i]);
                (*num_ports)++;
            }
        }
    }
    globfree(&glob_result);

    return ports;
}

size_t write_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    struct memory *mem = (struct memory *)userdata;
    size_t realsize = size * nmemb;
    char *new_data = realloc(mem->data, mem->size + realsize + 1);
    if (!new_data) {
        return 0;  // Out of memory
    }
    mem->data = new_data;
    memcpy(&(mem->data[mem->size]), ptr, realsize);
    mem->size += realsize;
    mem->data[mem->size] = 0;
    return realsize;
}

void calculate_bearing_distance(double user_lat, double user_lon, double spot_lat, double spot_lon, double *distance, double *bearing) {
    const double R = 3959.0;  // Earth's radius in miles
    double lat1 = user_lat * M_PI / 180.0;
    double lon1 = user_lon * M_PI / 180.0;
    double lat2 = spot_lat * M_PI / 180.0;
    double lon2 = spot_lon * M_PI / 180.0;

    double dlat = lat2 - lat1;
    double dlon = lon2 - lon1;
    double a = sin(dlat / 2.0) * sin(dlat / 2.0) + cos(lat1) * cos(lat2) * sin(dlon / 2.0) * sin(dlon / 2.0);
    double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    *distance = R * c;

    double y = sin(dlon) * cos(lat2);
    double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dlon);
    double bearing_rad = atan2(y, x);
    *bearing = bearing_rad * 180.0 / M_PI;
    if (*bearing < 0) *bearing += 360.0;
}

int compare_generic_by_age(const void *a, const void *b) {
    const generic_spot_t *spot_a = (const generic_spot_t *)a;
    const generic_spot_t *spot_b = (const generic_spot_t *)b;
    if (spot_a->age < spot_b->age) return -1;
    if (spot_a->age > spot_b->age) return 1;
    return 0;
}

void set_combo_box_text_active(GtkComboBoxText *combo, const char *text) {
    if (!combo || !text) return;

    GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(model, &iter);

    while (valid) {
        char *item_text;
        gtk_tree_model_get(model, &iter, 0, &item_text, -1);
        if (item_text && strcmp(item_text, text) == 0) {
            gtk_combo_box_set_active_iter(GTK_COMBO_BOX(combo), &iter);
            g_free(item_text);
            return;
        }
        g_free(item_text);
        valid = gtk_tree_model_iter_next(model, &iter);
    }

    // If text not found, default to first item
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
}
