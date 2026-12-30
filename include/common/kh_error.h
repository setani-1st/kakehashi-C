#ifndef KH_ERROR_H
#define KH_ERROR_H

typedef enum {
    KH_OK = 0,
    KH_ERR_ARGUMENT,
    KH_ERR_MEMORY,
    KH_ERR_PDF,
    KH_ERR_IO
} kh_error;

#endif