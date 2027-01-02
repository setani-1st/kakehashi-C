#ifndef KH_PIPELINE_H
#define KH_PIPELINE_H

#include "common/kh_error.h"
kh_error kh_pipeline_run(const char *pdf_path, const char *target_lang, int fake);

#endif