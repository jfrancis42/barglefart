// sota.c

#include "sota.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <curl/curl.h>
#include <json-c/json.h>

int sota_compare_spots_by_age(const void *a, const void *b) {
    const sota_spot_t *spot_a = (const sota_spot_t *)a;
    const sota_spot_t *spot_b = (const sota_spot_t *)b;
    if (spot_a->age < spot_b->age) return -1;
    if (spot_a->age > spot_b->age) return 1;
    return 0;
}

sota_spot_t *sota_fetch_spots(const char *url, size_t *num_spots) {
    CURL *curl;
    CURLcode res;
    struct memory mem = {NULL, 0};
    json_object *root = NULL;
    sota_spot_t *spots = NULL;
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
    spots = malloc(len * sizeof(sota_spot_t));
    if (!spots) {
        fprintf(stderr, "Failed to allocate memory for spots\n");
        goto cleanup;
    }

    size_t index = 0;
    for (size_t i = 0; i < len; i++) {
        json_object *obj = json_object_array_get_idx(root, i);
        if (!obj) continue;

        spots[index].id = json_object_get_int64(json_object_object_get(obj, "id"));

        const char *callsign = json_object_get_string(json_object_object_get(obj, "callsign"));
        spots[index].callsign = callsign ? strdup(callsign) : NULL;

        const char *assoc_code = json_object_get_string(json_object_object_get(obj, "associationCode"));
        spots[index].associationCode = assoc_code ? strdup(assoc_code) : NULL;

        const char *summit_code = json_object_get_string(json_object_object_get(obj, "summitCode"));
        spots[index].summitCode = summit_code ? strdup(summit_code) : NULL;

        const char *act_callsign = json_object_get_string(json_object_object_get(obj, "activatorCallsign"));
        spots[index].activatorCallsign = act_callsign ? strdup(act_callsign) : NULL;

        const char *md = json_object_get_string(json_object_object_get(obj, "mode"));
        spots[index].mode = md ? strdup(md) : NULL;

        const char *summit_details = json_object_get_string(json_object_object_get(obj, "summitDetails"));
        spots[index].summitDetails = summit_details ? strdup(summit_details) : NULL;

        const char *freq_str = json_object_get_string(json_object_object_get(obj, "frequency"));
        double freq_hz = 0.0;
        if (freq_str) {
            freq_hz = atof(freq_str) * 1000000.0;  // Convert MHz to Hz
        }
        spots[index].frequency = freq_hz;

        const char *stime = json_object_get_string(json_object_object_get(obj, "timeStamp"));
        double age = 0.0;
        time_t timestamp = 0;
        if (stime) {
            char time_buf[20];
            strncpy(time_buf, stime, 19);
            time_buf[19] = '\0';
            if (time_buf[10] == 'T') time_buf[10] = ' ';
            struct tm tm = {0};
            if (strptime(time_buf, "%Y-%m-%d %H:%M:%S", &tm)) {
                timestamp = timegm(&tm);
                age = difftime(current_time, timestamp);
            }
        }
        spots[index].timestamp = timestamp;
        spots[index].age = age;

        index++;
    }

    qsort(spots, index, sizeof(sota_spot_t), sota_compare_spots_by_age);
    *num_spots = index;

cleanup:
    if (root) json_object_put(root);
    if (mem.data) free(mem.data);
    curl_easy_cleanup(curl);
    return spots;
}

void sota_free_spots(sota_spot_t *spots, size_t num_spots) {
    if (!spots) return;
    for (size_t i = 0; i < num_spots; i++) {
        free(spots[i].callsign);
        free(spots[i].associationCode);
        free(spots[i].summitCode);
        free(spots[i].activatorCallsign);
        free(spots[i].mode);
        free(spots[i].summitDetails);
    }
    free(spots);
}
