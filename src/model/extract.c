#include "model/extract.h"
#include <mupdf/fitz.h>
#include <stdio.h>

static int is_space_rune(int c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
           c == 0x00A0 ||                  /* non-breaking space */
           (c >= 0x2000 && c <= 0x200B) || /* typographic spaces */
           c == 0x202F || c == 0x205F ||
           c == 0x3000 ||                  /* full-width space */
           c == 0xFEFF;
}

static int is_blank_line(const fz_stext_line *line)
{
    for (const fz_stext_char *ch = line->first_char; ch; ch = ch->next) {
        if (!is_space_rune(ch->c)) {
            return 0;
        }
    }
    return 1;
}

/* Adds one unit for each non-empty text block on a page. */
static kh_error add_page_units(fz_context *ctx, fz_stext_page *page,
                               fz_buffer *buf, kh_document *doc,
                               int page_number)
{
    for (fz_stext_block *block = page->first_block; block; block = block->next) {
        if (block->type != FZ_STEXT_BLOCK_TEXT) {
            continue;
        }

        fz_clear_buffer(ctx, buf);
        float size = 0;
        float last_x1 = 0;
        

        for (fz_stext_line *line = block->u.t.first_line; line; line = line->next) {
            if (is_blank_line(line)) {
                continue;
            }
            if (fz_buffer_storage(ctx, buf, NULL) > 0) {
                fz_append_byte(ctx, buf, '\n');
            }
            for (fz_stext_char *ch = line->first_char; ch; ch = ch->next) {
                last_x1 = line->bbox.x1;
                fz_append_rune(ctx, buf, ch->c);
                if (ch->size > size) {
                    size = ch->size;
                }
            }
        }


        const char *text = fz_string_from_buffer(ctx, buf);
        
        if (text[0] == '\0') {
            continue;
        }

        kh_error err = kh_document_add_unit(doc, KH_UNIT_UNKNOWN,
                                            page_number, text);
        if (err != KH_OK) {
            return err;
        }
        
        kh_unit *unit = &doc->units[doc->count - 1];
        unit->x0 = block->bbox.x0;
        unit->y0 = block->bbox.y0;
        unit->x1 = block->bbox.x1;
        unit->y1 = block->bbox.y1;
        unit->font_size = size;
        unit->last_line_x1 = last_x1; 
    }
    return KH_OK;
}

kh_error kh_extract_pdf(kh_document *doc)
{
    if (doc == NULL || doc->source_path == NULL) {
        return KH_ERR_ARGUMENT;
    }

    fz_context *ctx = fz_new_context(NULL, NULL, FZ_STORE_DEFAULT);
    if (ctx == NULL) {
        return KH_ERR_MEMORY;
    }

    fz_document *pdf = NULL;
    fz_stext_page *page = NULL;
    fz_buffer *buf = NULL;
    kh_error result = KH_OK;

    fz_var(pdf);
    fz_var(page);
    fz_var(buf);
    fz_var(result);

    fz_try(ctx) {
        fz_register_document_handlers(ctx);
        pdf = fz_open_document(ctx, doc->source_path);
        buf = fz_new_buffer(ctx, 1024);

        int pages = fz_count_pages(ctx, pdf);
        for (int i = 0; i < pages && result == KH_OK; i++) {
            page = fz_new_stext_page_from_page_number(ctx, pdf, i, NULL);
            result = add_page_units(ctx, page, buf, doc, i + 1);
            fz_drop_stext_page(ctx, page);
            page = NULL;
        }
    }
    fz_always(ctx) {
        fz_drop_stext_page(ctx, page);
        fz_drop_buffer(ctx, buf);
        fz_drop_document(ctx, pdf);
    }
    fz_catch(ctx) {
        fprintf(stderr, "MuPDF: %s\n", fz_caught_message(ctx));
        result = KH_ERR_PDF;
    }

    fz_drop_context(ctx);
    return result;
}