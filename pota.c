// pota.c

#include "pota.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <curl/curl.h>
#include <json-c/json.h>

int pota_compare_spots_by_age(const void *a, const void *b) {
    const pota_spot_t *spot_a = (const pota_spot_t *)a;
    const pota_spot_t *spot_b = (const pota_spot_t *)b;
    if (spot_a->age < spot_b->age) return -1;
    if (spot_a->age > spot_b->age) return 1;
    return 0;
}

pota_spot_t *pota_fetch_spots(const char *url, double user_lat, double user_lon, size_t *num_spots) {
    CURL *curl;
    CURLcode res;
    struct memory mem = {NULL, 0};
    json_object *root = NULL;
    pota_spot_t *spots = NULL;
    *num_spots = 0;
    time_t current_time = time(NULL);

    curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "Failed to initialize curl\n");
        return NULL;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &mem);

    res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
        goto cleanup;
    }

    root = json_tokener_parse(mem.data);
    if (!root || !json_object_is_type(root, json_type_array)) {
        fprintf(stderr, "Failed to parse JSON or not an array\n");
        goto cleanup;
    }

    size_t len = json_object_array_length(root);
    spots = malloc(len * sizeof(pota_spot_t));
    if (!spots) {
        fprintf(stderr, "Failed to allocate memory for spots\n");
        goto cleanup;
    }

    size_t index = 0;
    for (size_t i = 0; i < len; i++) {
        json_object *obj = json_object_array_get_idx(root, i);
        if (!obj) continue;

        spots[index].spotId = json_object_get_int64(json_object_object_get(obj, "spotId"));

        const char *act = json_object_get_string(json_object_object_get(obj, "activator"));
        spots[index].activator = act ? strdup(act) : NULL;

        const char *freq_str = json_object_get_string(json_object_object_get(obj, "frequency"));
        double freq_hz = 0.0;
        if (freq_str) {
            freq_hz = atof(freq_str) * 1000.0;  // Convert kHz to Hz
        }
        spots[index].frequency = (long)freq_hz;

        const char *md = json_object_get_string(json_object_object_get(obj, "mode"));
        spots[index].mode = md ? strdup(md) : NULL;

        const char *ref = json_object_get_string(json_object_object_get(obj, "reference"));
        spots[index].reference = ref ? strdup(ref) : NULL;
        spots[index].program[0] = '\0';
        if (ref && strlen(ref) >= 2) {
            strncpy(spots[index].program, ref, 2);
            spots[index].program[2] = '\0';
        }

        const char *nm = json_object_get_string(json_object_object_get(obj, "name"));
        spots[index].name = nm ? strdup(nm) : NULL;

        spots[index].latitude = json_object_get_double(json_object_object_get(obj, "latitude"));
        spots[index].longitude = json_object_get_double(json_object_object_get(obj, "longitude"));

        const char *stime = json_object_get_string(json_object_object_get(obj, "spotTime"));
        double age = 0.0;
        time_t timestamp = 0;
        if (stime) {
            struct tm tm = {0};
            if (strptime(stime, "%Y-%m-%dT%H:%M:%S", &tm)) {
                timestamp = timegm(&tm);
                age = difftime(current_time, timestamp);
            }
        }
        spots[index].timestamp = timestamp;
        spots[index].age = age;

        calculate_bearing_distance(user_lat, user_lon, spots[index].latitude, spots[index].longitude,
                                  &spots[index].distance, &spots[index].bearing);

        index++;
    }

    qsort(spots, index, sizeof(pota_spot_t), pota_compare_spots_by_age);
    *num_spots = index;

cleanup:
    if (root) json_object_put(root);
    if (mem.data) free(mem.data);
    curl_easy_cleanup(curl);
    return spots;
}

void pota_free_spots(pota_spot_t *spots, size_t num_spots) {
    if (!spots) return;
    for (size_t i = 0; i < num_spots; i++) {
        free(spots[i].activator);
        free(spots[i].mode);
        free(spots[i].reference);
        free(spots[i].name);
    }
    free(spots);
}
