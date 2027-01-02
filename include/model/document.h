#ifndef KH_DOCUMENT_H
#define KH_DOCUMENT_H

#include <stddef.h>
#include "common/kh_error.h"

typedef enum {
    KH_UNIT_UNKNOWN,
    KH_UNIT_HEADING,
    KH_UNIT_PARAGRAPH,
    KH_UNIT_BULLET,
    KH_UNIT_NUMBER
} kh_unit_type;

typedef enum {
    KH_STATUS_PENDING,
    KH_STATUS_DONE,
    KH_STATUS_FAILED
} kh_unit_status;

typedef struct {
    char id[24];
    kh_unit_type type;
    kh_unit_status status;
    int page;
    int last_page;          /* differs from page if merged across pages */
    float x0, y0, x1, y1;   /* block position on the page */
    float font_size;
    float last_line_x1;
    char *source;       /* owned by the document */
    char *translation;  /* owned; NULL until translated */
} kh_unit;

typedef struct {
    char *source_path;
    char *target_lang;
    kh_unit *units;
    size_t count;
    size_t capacity;
} kh_document;

kh_error kh_document_init(kh_document *doc, const char *source_path,
                          const char *target_lang);
kh_error kh_document_add_unit(kh_document *doc, kh_unit_type type,
                              int page, const char *text);
kh_error kh_document_set_translation(kh_document *doc, size_t index,
                                     const char *translation);
void kh_document_free(kh_document *doc);

#endif