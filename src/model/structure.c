#include "model/structure.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/marker.h"

/* Decodes the UTF-8 character that starts at s. */
static uint32_t decode_utf8(const unsigned char *s)
{
    if (s[0] < 0x80) return s[0];

    int extra = s[0] >= 0xF0 ? 3 : s[0] >= 0xE0 ? 2 : 1;
    uint32_t c = s[0] & (0x3F >> extra);
    for (int i = 1; i <= extra && (s[i] & 0xC0) == 0x80; i++) {
        c = (c << 6) | (s[i] & 0x3F);
    }
    return c;
}

static int is_cjk(uint32_t c)
{
    return (c >= 0x3000 && c <= 0x30FF) ||   /* punctuation, kana */
           (c >= 0x3400 && c <= 0x4DBF) ||   /* kanji extension A */
           (c >= 0x4E00 && c <= 0x9FFF) ||   /* kanji */
           (c >= 0xF900 && c <= 0xFAFF) ||   /* compatibility kanji */
           (c >= 0xFF00 && c <= 0xFFEF) ||   /* full-width forms */
           (c >= 0x20000 && c <= 0x3FFFF);   /* rare kanji */
}

static int is_blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/* Rewrites text in place. The result is never longer than the input. */
static void join_lines(char *text)
{
    unsigned char *s = (unsigned char *)text;
    size_t r = 0;  /* read position */
    size_t w = 0;  /* write position */

    while (text[r] != '\0') {
        if (text[r] != '\n') {
            text[w++] = text[r++];
            continue;
        }

        while (w > 0 && is_blank(text[w - 1])) w--;
        while (text[r] == '\n' || is_blank(text[r])) r++;
        if (w == 0 || text[r] == '\0') continue;

        /* Find the start of the last character already written. */
        size_t prev = w - 1;
        while (prev > 0 && (s[prev] & 0xC0) == 0x80) prev--;

        int hyphenated = w > 1 && s[w - 1] == '-' && isalpha(s[w - 2]);

        if (!hyphenated && !is_cjk(decode_utf8(s + prev)) &&
            !is_cjk(decode_utf8(s + r))) {
            text[w++] = ' ';
        }
    }

    while (w > 0 && is_blank(text[w - 1])) w--;
    text[w] = '\0';
}

kh_error kh_structure_join_lines(kh_document *doc)
{
    if (doc == NULL) {
        return KH_ERR_ARGUMENT;
    }
    for (size_t i = 0; i < doc->count; i++) {
        join_lines(doc->units[i].source);
    }
    return KH_OK;
}

static int ends_sentence(const char *text)
{
    static const char *marks[] = {".", "!", "?", "。", "！", "？"};
    size_t len = strlen(text);
    while (len > 0 && is_blank(text[len - 1])) len--;

    for (size_t i = 0; i < sizeof marks / sizeof *marks; i++) {
        size_t n = strlen(marks[i]);
        if (len >= n && memcmp(text + len - n, marks[i], n) == 0) return 1;
    }
    return 0;
}

static float page_right_edge(const kh_document *doc, int page)
{
    float right = 0;
    for (size_t i = 0; i < doc->count; i++) {
        const kh_unit *u = &doc->units[i];
        if ((u->page == page || u->last_page == page) && u->x1 > right) {
            right = u->x1;
        }
    }
    return right;
}

/* How much space a wrapped line may leave: enough for the next word. */
static float wrap_slack(const char *next, float size)
{
    float slack = 1.5f * size;
    const unsigned char *s = (const unsigned char *)next;
    if (is_cjk(decode_utf8(s))) return slack;

    int chars = 0;
    for (; *s != '\0' && *s != ' ' && *s != '\n' && chars < 16; s++) {
        if ((*s & 0xC0) != 0x80) chars++;   /* count characters, not bytes */
    }

    float word = (0.5f * chars + 0.25f) * size;   /* rough width */
    return word > slack ? word : slack;
}

static int continues(const kh_document *doc, const kh_unit *a,
                     const kh_unit *b)
{
    float size = a->font_size;
    float size_diff = b->font_size - size;
    float indent = a->x0 - b->x0;
    float gap = b->y0 - a->y1;
    int same_page = b->page == a->last_page;
    int next_page = b->page == a->last_page + 1;
    int in_list = kh_marker_find(a->source) != KH_MARKER_NONE;

    /* Wrapped list lines are often indented further than the marker. */
    float min_indent = in_list ? -4.0f * size : -0.5f * size;
    float max_indent = in_list ? 0.5f * size : 1.5f * size;

    return kh_marker_find(b->source) == KH_MARKER_NONE &&
           (same_page || next_page) &&
           size_diff > -0.5f && size_diff < 0.5f &&
           indent > min_indent && indent < max_indent &&
           (next_page || gap < size) &&   /* no gap test across pages */
           a->last_line_x1 >= page_right_edge(doc, a->last_page)
                              - wrap_slack(b->source, size) &&
           !ends_sentence(a->source);
}


/* Appends b's text to a, on a new line, and frees b's text. */
static kh_error append_unit(kh_unit *a, kh_unit *b)
{
    size_t a_len = strlen(a->source);
    size_t b_len = strlen(b->source);
    char *text = realloc(a->source, a_len + b_len + 2);
    if (text == NULL) return KH_ERR_MEMORY;

    text[a_len] = '\n';
    memcpy(text + a_len + 1, b->source, b_len + 1);
    a->source = text;

    if (b->x0 < a->x0) a->x0 = b->x0;
    if (b->x1 > a->x1) a->x1 = b->x1;
    a->y1 = b->y1;
    a->last_line_x1 = b->last_line_x1;
    a->last_page = b->last_page;

    free(b->source);
    b->source = NULL;
    return KH_OK;
}

kh_error kh_structure_merge_wrapped(kh_document *doc)
{
    if (doc == NULL) return KH_ERR_ARGUMENT;

    size_t w = 0;   /* number of units kept */
    for (size_t r = 0; r < doc->count; r++) {
            if (w > 0) {
            kh_unit *a = &doc->units[w - 1];
            kh_unit *b = &doc->units[r];

            if (kh_marker_only(a->source) && a->page == b->page &&
                b->y0 - a->y1 < b->font_size) {
                if (kh_marker_find(b->source) == KH_MARKER_BULLET) {
                    a->source[0] = '\0';   /* b has its own bullet */
                }
                a->font_size = b->font_size;

                kh_error err = append_unit(a, b);
                if (err != KH_OK) {
                    while (r < doc->count) doc->units[w++] = doc->units[r++];
                    doc->count = w;
                    return err;
                }
                if (a->source[0] == '\n') {
                    memmove(a->source, a->source + 1, strlen(a->source));
                }
                continue;
            }
        }
        if (w > 0 && continues(doc, &doc->units[w - 1], &doc->units[r])) {
            kh_error err = append_unit(&doc->units[w - 1], &doc->units[r]);
            if (err != KH_OK) {
                /* Close the gap so the document can still be freed. */
                while (r < doc->count) doc->units[w++] = doc->units[r++];
                doc->count = w;
                return err;
            }
            continue;
        }
        doc->units[w] = doc->units[r];
        snprintf(doc->units[w].id, sizeof doc->units[w].id, "u%06zu", w + 1);
        w++;
    }
    doc->count = w;
    return KH_OK;
}

/* The font size that covers the most text. Ties go to the smaller size. */
static float body_font_size(const kh_document *doc)
{
    float best_size = 0;
    size_t best_total = 0;

    for (size_t i = 0; i < doc->count; i++) {
        float size = doc->units[i].font_size;
        size_t total = 0;

        for (size_t j = 0; j < doc->count; j++) {
            float diff = doc->units[j].font_size - size;
            if (diff > -0.5f && diff < 0.5f) {
                total += strlen(doc->units[j].source);
            }
        }
        if (total > best_total ||
            (total == best_total && size < best_size)) {
            best_total = total;
            best_size = size;
        }
    }
    return best_size;
}

kh_error kh_structure_classify(kh_document *doc)
{
    if (doc == NULL) return KH_ERR_ARGUMENT;

    float body = body_font_size(doc);
    for (size_t i = 0; i < doc->count; i++) {
        kh_unit *u = &doc->units[i];
        int larger = u->font_size >= body * 1.15f;
        int is_short = strlen(u->source) <= 200;   /* bytes */

        kh_marker marker = kh_marker_find(u->source);
        if (larger && is_short)              u->type = KH_UNIT_HEADING;
        else if (marker == KH_MARKER_BULLET) u->type = KH_UNIT_BULLET;
        else if (marker == KH_MARKER_NUMBER) u->type = KH_UNIT_NUMBER;
        else                                 u->type = KH_UNIT_PARAGRAPH;
    }
    return KH_OK;
}