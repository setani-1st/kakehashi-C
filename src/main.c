#include <stdio.h>
#include <stdlib.h>
#include "model/document.h"
#include "model/extract.h"
#include "model/structure.h"
#include "model/store.h"
#include "model/translate.h"
#include "common/kh_error.h"
#include "view/pdf_view.h"


int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s file.pdf\n", argv[0]);
        return EXIT_FAILURE;
    }

    kh_document doc;
    if (kh_document_init(&doc, argv[1], "en") != KH_OK) {
        fprintf(stderr, "init failed\n");
        return EXIT_FAILURE;
    }

    kh_error err = kh_extract_pdf(&doc);
     if (err == KH_OK) {
        err = kh_structure_merge_wrapped(&doc);
    }
    if (err == KH_OK) {
        err = kh_structure_join_lines(&doc);
    }
        if (err == KH_OK) {
        err = kh_structure_classify(&doc);
    }
        if (err == KH_OK) {
        err = kh_store_save_units(&doc, "work/units.jsonl");
    }
    if (err == KH_OK) {
        err = kh_translate_fake(&doc);
    }
    if (err == KH_OK) {
        err = kh_store_save_units(&doc, "work/translated.jsonl");
    }
    if (err == KH_OK) {
        err = kh_view_write_pdf(&doc, "work/output.html",
                                "work/output.pdf");
    }

    if (err == KH_OK) {
        printf("%zu units\n", doc.count);
        for (size_t i = 0; i < doc.count; i++) {
            const kh_unit *u = &doc.units[i];
            printf("\n[%s] %s, size %.1f\n%s\n", u->id,
                   u->type == KH_UNIT_HEADING ? "HEADING" : "paragraph",
                   u->font_size, u->source);
        }
    } else {
        fprintf(stderr, "extraction failed (error %d)\n", err);
    }

    kh_document_free(&doc);
    return err == KH_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}