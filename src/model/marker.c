#include "model/marker.h"
#include <string.h>

static int eat(const char **s, const char *prefix)
{
    size_t n = strlen(prefix);
    if (strncmp(*s, prefix, n) != 0) return 0;
    *s += n;
    return 1;
}

/* Counts ASCII and full-width digits. */
static int eat_digits(const char **s)
{
    int count = 0;
    for (;;) {
        const unsigned char *u = (const unsigned char *)*s;
        if (u[0] >= '0' && u[0] <= '9') *s += 1;
        else if (u[0] == 0xEF && u[1] == 0xBC && u[2] >= 0x90 && u[2] <= 0x99) *s += 3;
        else return count;
        count++;
    }
}

kh_marker kh_marker_find(const char *s)
{
    while (eat(&s, " ") || eat(&s, "\t") || eat(&s, "　")) {}

    static const char *bullets[] = {"•", "●", "◦", "▪", "‣", "・", "- ", "* "};
    for (size_t i = 0; i < sizeof bullets / sizeof *bullets; i++) {
        if (strncmp(s, bullets[i], strlen(bullets[i])) == 0) return KH_MARKER_BULLET;
    }

    const unsigned char *u = (const unsigned char *)s;
    if (u[0] == 0xE2 && u[1] == 0x91 && u[2] >= 0xA0 && u[2] <= 0xB3) {
        return KH_MARKER_NUMBER;   /* ① to ⑳ */
    }

    int open = eat(&s, "(") || eat(&s, "（");
    int digits = eat_digits(&s);
    if (digits < 1 || digits > 3) return KH_MARKER_NONE;   /* not a year */

    if (open) {
        return eat(&s, ")") || eat(&s, "）") ? KH_MARKER_NUMBER : KH_MARKER_NONE;
    }
    if (eat(&s, "．") || eat(&s, "）")) return KH_MARKER_NUMBER;
    if ((eat(&s, ".") || eat(&s, ")")) && (*s == ' ' || *s == '\t' || *s == '\0')) {
        return KH_MARKER_NUMBER;
    }
    return KH_MARKER_NONE;
}

int kh_marker_only(const char *s)
{
    static const char *skip[] = {"•", "●", "◦", "▪", "‣", "・",
                                 " ", "\t", "\n", "　"};
    int bullets = 0;

    while (*s != '\0') {
        size_t i = 0;
        while (i < sizeof skip / sizeof *skip && !eat(&s, skip[i])) i++;
        if (i == sizeof skip / sizeof *skip) return 0;   /* real text */
        if (i < 6) bullets++;
    }
    return bullets > 0;
}