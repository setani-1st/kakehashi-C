#include <stdio.h>
#include <stdlib.h>
#include "model/document.h"

int main(void)
{
    kh_document doc;
    if (kh_document_init(&doc, "sample.pdf", "en") != KH_OK) {
        fprintf(stderr, "init failed\n");
        return EXIT_FAILURE;
    }

    if (kh_document_add_unit(&doc, KH_UNIT_HEADING, 1, "授業概要") != KH_OK ||
        kh_document_add_unit(&doc, KH_UNIT_PARAGRAPH, 1,
                             "この授業ではC言語を学びます。") != KH_OK ||
        kh_document_set_translation(&doc, 0, "Course overview") != KH_OK) {
        fprintf(stderr, "test setup failed\n");
        kh_document_free(&doc);
        return EXIT_FAILURE;
    }

    printf("%s -> %s\n", doc.source_path, doc.target_lang);
    for (size_t i = 0; i < doc.count; i++) {
        const kh_unit *u = &doc.units[i];
        printf("%s  page %d  type %d  status %d\n",
               u->id, u->page, u->type, u->status);
        printf("  source:      %s\n", u->source);
        printf("  translation: %s\n",
               u->translation ? u->translation : "(none)");
    }

    kh_document_free(&doc);
    return EXIT_SUCCESS;
}