#include "model/document.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *copy_string(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);
    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

kh_error kh_document_init(kh_document *doc, const char *source_path,
                          const char *target_lang)
{
    if (doc == NULL || source_path == NULL || target_lang == NULL) {
        return KH_ERR_ARGUMENT;
    }

    *doc = (kh_document){0};
    doc->source_path = copy_string(source_path);
    doc->target_lang = copy_string(target_lang);

    if (doc->source_path == NULL || doc->target_lang == NULL) {
        kh_document_free(doc);
        return KH_ERR_MEMORY;
    }
    return KH_OK;
}

kh_error kh_document_add_unit(kh_document *doc, kh_unit_type type,
                              int page, const char *text)
{
    if (doc == NULL || text == NULL || page < 1) {
        return KH_ERR_ARGUMENT;
    }

    if (doc->count == doc->capacity) {
        size_t new_capacity = doc->capacity ? doc->capacity * 2 : 16;
        if (new_capacity > SIZE_MAX / sizeof *doc->units) {
            return KH_ERR_MEMORY;
        }
        kh_unit *grown = realloc(doc->units,
                                 new_capacity * sizeof *grown);
        if (grown == NULL) {
            return KH_ERR_MEMORY;
        }
        doc->units = grown;
        doc->capacity = new_capacity;
    }

    char *source = copy_string(text);
    if (source == NULL) {
        return KH_ERR_MEMORY;
    }

    kh_unit *unit = &doc->units[doc->count];
    *unit = (kh_unit){
        .type = type,
        .status = KH_STATUS_PENDING,
        .page = page,
        .last_page = page,
        .source = source
    };
    snprintf(unit->id, sizeof unit->id, "u%06zu", doc->count + 1);
    doc->count++;
    return KH_OK;
}

kh_error kh_document_set_translation(kh_document *doc, size_t index,
                                     const char *translation)
{
    if (doc == NULL || translation == NULL || index >= doc->count) {
        return KH_ERR_ARGUMENT;
    }

    char *copy = copy_string(translation);
    if (copy == NULL) {
        return KH_ERR_MEMORY;
    }

    free(doc->units[index].translation);
    doc->units[index].translation = copy;
    doc->units[index].status = KH_STATUS_DONE;
    return KH_OK;
}

void kh_document_free(kh_document *doc)
{
    if (doc == NULL) {
        return;
    }
    for (size_t i = 0; i < doc->count; i++) {
        free(doc->units[i].source);
        free(doc->units[i].translation);
    }
    free(doc->units);
    free(doc->source_path);
    free(doc->target_lang);
    *doc = (kh_document){0};
}