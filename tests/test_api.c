#include <stdio.h>
#include <stdlib.h>
#include "model/api.h"

int main(void)
{
    char *reply;
    if (kh_api_chat("Translate into English. Reply with the translation only.",
                    "よろしくお願いします。", 0,&reply) != KH_OK) {
        return EXIT_FAILURE;
    }
    puts(reply);
    free(reply);
    return EXIT_SUCCESS;
}