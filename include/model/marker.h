#ifndef KH_MARKER_H
#define KH_MARKER_H

typedef enum { KH_MARKER_NONE, KH_MARKER_BULLET, KH_MARKER_NUMBER } kh_marker;

/* Tells whether a line of UTF-8 text starts with a list marker. */
kh_marker kh_marker_find(const char *s);
/* True if the text is nothing but bullet symbols and spaces. */
int kh_marker_only(const char *s);
#endif