#ifndef KH_STORE_H
#define KH_STORE_H

#include "common/kh_error.h"
#include "model/document.h"

/* Writes one JSON object per unit. Replaces the file at path. */
kh_error kh_store_save_units(const kh_document *doc, const char *path);

#endif