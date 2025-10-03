// rig.h

#ifndef RIG_H
#define RIG_H

#include <gtk/gtk.h>
#include <hamlib/rig.h>

typedef struct {
    rig_model_t model;
    int baudrate;
    int databits;
    int stopbits;
    int parity;
    int handshake;
    const char *port;
} rig_settings_t;

int add_rig(const struct rig_caps *caps, void *data);
void get_rig_settings(rig_settings_t *settings);
void reinitialize_rig(const rig_settings_t *settings);
void cleanup_rig(void);
void set_rig_frequency_and_mode(double frequency, const char *mode);

#endif
