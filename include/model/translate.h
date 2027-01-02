#ifndef KH_TRANSLATE_H
#define KH_TRANSLATE_H

#include "common/kh_error.h"
#include "model/document.h"

/* Fake translation for now: "[lang] original text". */
kh_error kh_translate_fake(kh_document *doc);
kh_error kh_translate_chunk(kh_document *doc, size_t *next);

#endif