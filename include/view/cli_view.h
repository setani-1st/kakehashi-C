#ifndef KH_CLI_VIEW_H
#define KH_CLI_VIEW_H

#include "common/kh_error.h"
#include "model/document.h"

void kh_view_usage(const char *program);
void kh_view_error(const char *stage, kh_error err);
void kh_view_summary(const kh_document *doc, const char *output_path);
void kh_view_progress(size_t done, size_t total);
#endif