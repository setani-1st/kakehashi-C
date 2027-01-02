#include "controller/pipeline.h"

#include <errno.h>
#include <sys/stat.h>

#include "model/document.h"
#include "model/extract.h"
#include "model/store.h"
#include "model/structure.h"
#include "model/translate.h"
#include "view/cli_view.h"
#include "view/pdf_view.h"

/* Runs one stage, stopping the pipeline if it fails. */
#define STAGE(name, call)                      \
    do {                                       \
        err = (call);                          \
        if (err != KH_OK) {                    \
            kh_view_error(name, err);          \
            goto cleanup;                      \
        }                                      \
    } while (0)

kh_error kh_pipeline_run(const char *pdf_path, const char *target_lang, int fake)
{
    kh_document doc = {0};
    kh_error err;

    if (mkdir("work", 0755) != 0 && errno != EEXIST) {
        kh_view_error("create work folder", KH_ERR_IO);
        return KH_ERR_IO;
    }

    STAGE("init", kh_document_init(&doc, pdf_path, target_lang));
    STAGE("extract", kh_extract_pdf(&doc));
    STAGE("merge", kh_structure_merge_wrapped(&doc));
    STAGE("join", kh_structure_join_lines(&doc));
    STAGE("classify", kh_structure_classify(&doc));
    STAGE("save units", kh_store_save_units(&doc, "work/units.jsonl"));
        if (fake) {
        STAGE("translate", kh_translate_fake(&doc));
        STAGE("save translation",
              kh_store_save_units(&doc, "work/translated.jsonl"));
    } else {
        size_t next = 0;
        while (next < doc.count) {
            STAGE("translate", kh_translate_chunk(&doc, &next));
            STAGE("save translation",
                  kh_store_save_units(&doc, "work/translated.jsonl"));
            kh_view_progress(next, doc.count);
        }
    }
    STAGE("render", kh_view_write_pdf(&doc, "work/output.html",
                                      "work/output.pdf"));

    kh_view_summary(&doc, "work/output.pdf");

cleanup:
    kh_document_free(&doc);
    return err;
}