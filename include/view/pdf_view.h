#ifndef KH_PDF_VIEW_H
#define KH_PDF_VIEW_H

#include "common/kh_error.h"
#include "model/document.h"

kh_error kh_view_write_pdf(const kh_document *doc, const char *html_path,
                           const char *pdf_path);

#endif