#include "model/translate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

kh_error kh_translate_fake(kh_document *doc)
{
    if (doc == NULL) return KH_ERR_ARGUMENT;

    for (size_t i = 0; i < doc->count; i++) {
        if (doc->units[i].status == KH_STATUS_DONE) continue;

        size_t size = strlen(doc->target_lang) +
                      strlen(doc->units[i].source) + 4;  /* [ ] space \0 */
        char *text = malloc(size);
        if (text == NULL) return KH_ERR_MEMORY;

        snprintf(text, size, "[%s] %s", doc->target_lang,
                 doc->units[i].source);
        kh_error err = kh_document_set_translation(doc, i, text);
        free(text);
        if (err != KH_OK) return err;
    }
    return KH_OK;
}