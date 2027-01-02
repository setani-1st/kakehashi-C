#include "view/cli_view.h"

#include <stdio.h>

void kh_view_usage(const char *program)
{
    fprintf(stderr, "usage: %s file.pdf [language]\n", program);
}

void kh_view_error(const char *stage, kh_error err)
{
    fprintf(stderr, "error: %s failed (code %d)\n", stage, err);
}

void kh_view_summary(const kh_document *doc, const char *output_path)
{
    printf("%zu units translated to \"%s\"\nSaved: %s\n",
           doc->count, doc->target_lang, output_path);
}
void kh_view_progress(size_t done, size_t total)
{
    printf("translated %zu of %zu units\n", done, total);
    fflush(stdout);
}