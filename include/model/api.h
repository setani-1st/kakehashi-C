#ifndef KH_API_H
#define KH_API_H

#include "common/kh_error.h"

/* Sends one chat request. On success, free(*reply) after use. */
kh_error kh_api_chat(const char *system, const char *user, int json_mode, char **reply);

#endif