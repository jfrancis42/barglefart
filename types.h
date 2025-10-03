// types.h
#ifndef TYPES_H
#define TYPES_H

#include <stddef.h> // For size_t
#include <time.h>   // For time_t
#include <gtk/gtk.h> // For GtkWidget

enum SpotType { POTA, SOTA };

typedef struct {
    long spotId;
    char *activator;
    long frequency; // Frequency in Hz
    char *mode;
    char *reference;
    char *name;
    double latitude;
    double longitude;
    char program[3];
    time_t timestamp;
    double age;     // Age in seconds
    double distance; // Distance in miles
    double bearing;  // Bearing in degrees
} pota_spot_t;

typedef struct {
    long id;
    char *callsign;
    char *associationCode;
    char *summitCode;
    char *activatorCallsign;
    char *mode;
    char *summitDetails;
    double frequency; // Frequency in Hz
    time_t timestamp;
    double age;     // Age in seconds
} sota_spot_t;

typedef struct {
    enum SpotType type;
    long id; // spotId for POTA, id for SOTA
    double age;
    void *specific;
} generic_spot_t;

struct memory {
    char *data;
    size_t size;
};

typedef struct {
    const char *name;
    double low;
    double high;
    GtkWidget *check;
} band_t;

typedef struct {
    char *text;
    GtkWidget *label;
} UpdateData;

enum ListType { UNHEARD, HEARD, WORKED };

typedef struct {
    enum SpotType type;
    long id;
    time_t timestamp;
} spot_record_t;

#endif
