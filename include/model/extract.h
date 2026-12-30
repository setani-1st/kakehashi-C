#ifndef KH_EXTRACT_H
#define KH_EXTRACT_H

#include "common/kh_error.h"
#include "model/document.h"

/*
 * Reads the PDF at doc->source_path and appends one unit
 * per text block. The document must already be initialized.
 * On error, units added so far remain; free the document as usual.
 */
kh_error kh_extract_pdf(kh_document *doc);

#endif