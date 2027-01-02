#include "view/pdf_view.h"

#include <spawn.h>
#include <stdio.h>
#include <sys/wait.h>

extern char **environ;

/* Stops document text from being read as HTML. */
static void write_escaped(FILE *f, const char *s)
{
    for (; *s; s++) {
        if (*s == '&') fputs("&amp;", f);
        else if (*s == '<') fputs("&lt;", f);
        else if (*s == '>') fputs("&gt;", f);
        else fputc(*s, f);
    }
}

static kh_error write_html(const kh_document *doc, const char *path)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) return KH_ERR_IO;

    fputs("<!DOCTYPE html>\n<html>\n<head><meta charset=\"utf-8\">"
          "<title>Translation</title></head>\n<body>\n", f);

    for (size_t i = 0; i < doc->count; i++) {
        const kh_unit *u = &doc->units[i];
        const char *tag = u->type == KH_UNIT_HEADING ? "h1" : "p";

        const char *cls = u->type == KH_UNIT_BULLET ? " class=\"bullet\""
                        : u->type == KH_UNIT_NUMBER ? " class=\"number\"" : "";
        fprintf(f, "<%s%s>", tag, cls);
        write_escaped(f, u->translation ? u->translation : u->source);
        fprintf(f, "</%s>\n", tag);
    }
    fputs("</body>\n</html>\n", f);

    int failed = ferror(f);
    if (fclose(f) != 0 || failed) return KH_ERR_IO;
    return KH_OK;
}

kh_error kh_view_write_pdf(const kh_document *doc, const char *html_path,
                           const char *pdf_path)
{
    if (doc == NULL || html_path == NULL || pdf_path == NULL) {
        return KH_ERR_ARGUMENT;
    }
    kh_error err = write_html(doc, html_path);
    if (err != KH_OK) return err;

    char *args[] = {"weasyprint", "-s", "templates/style.css",
                    (char *)html_path, (char *)pdf_path, NULL};
    pid_t pid;
    int status;
    if (posix_spawnp(&pid, args[0], NULL, NULL, args, environ) != 0 ||
        waitpid(pid, &status, 0) < 0 ||
        !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return KH_ERR_RENDER;
    }
    return KH_OK;
}