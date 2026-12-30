#include "model/store.h"

#include <cjson/cJSON.h>
#include <stdio.h>

static char *unit_to_json(const kh_unit *u)
{
    cJSON *obj = cJSON_CreateObject();
    if (obj == NULL) return NULL;

    const char *type = u->type == KH_UNIT_HEADING   ? "heading"
                     : u->type == KH_UNIT_PARAGRAPH ? "paragraph"
                                                    : "unknown";
    char *line = NULL;

    if (cJSON_AddStringToObject(obj, "id", u->id) &&
        cJSON_AddStringToObject(obj, "type", type) &&
        cJSON_AddNumberToObject(obj, "page", u->page) &&
        cJSON_AddStringToObject(obj, "text", u->source) &&
        (u->translation == NULL ||
         cJSON_AddStringToObject(obj, "translation", u->translation))) {
        line = cJSON_PrintUnformatted(obj);
    }
    cJSON_Delete(obj);
    return line;
}

kh_error kh_store_save_units(const kh_document *doc, const char *path)
{
    if (doc == NULL || path == NULL) return KH_ERR_ARGUMENT;

    /* Write to a temporary file, so a failure can't damage the old one. */
    char tmp[1024];
    int n = snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (n < 0 || (size_t)n >= sizeof tmp) return KH_ERR_ARGUMENT;

    FILE *file = fopen(tmp, "w");
    if (file == NULL) return KH_ERR_IO;

    kh_error result = KH_OK;
    for (size_t i = 0; i < doc->count && result == KH_OK; i++) {
        char *line = unit_to_json(&doc->units[i]);
        if (line == NULL) {
            result = KH_ERR_MEMORY;
        } else if (fprintf(file, "%s\n", line) < 0) {
            result = KH_ERR_IO;
        }
        cJSON_free(line);
    }

    if (fclose(file) != 0 && result == KH_OK) result = KH_ERR_IO;
    if (result == KH_OK && rename(tmp, path) != 0) result = KH_ERR_IO;
    if (result != KH_OK) remove(tmp);
    return result;
}