#ifndef KH_STRUCTURE_H
#define KH_STRUCTURE_H

#include "common/kh_error.h"
#include "model/document.h"

kh_error kh_structure_merge_wrapped(kh_document *doc);
/* Joins the wrapped lines inside each unit's source text. */
kh_error kh_structure_join_lines(kh_document *doc);
kh_error kh_structure_classify(kh_document *doc);

#endif