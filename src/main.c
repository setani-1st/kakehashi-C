#include <stdio.h>
#include <stdlib.h>
#include "model/document.h"
#include "model/extract.h"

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
        printf("%zu units\n", doc.count);
        for (size_t i = 0; i < doc.count; i++) {
            printf("\n[%s] page %d\n%s\n", doc.units[i].id,
                   doc.units[i].page, doc.units[i].source);
        }
    } else {
        fprintf(stderr, "extraction failed (error %d)\n", err);
    }

    kh_document_free(&doc);
    return err == KH_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}