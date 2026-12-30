#include <stdlib.h>
#include "controller/pipeline.h"
#include "view/cli_view.h"

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3) {
        kh_view_usage(argv[0]);
        return EXIT_FAILURE;
    }
    const char *lang = argc == 3 ? argv[2] : "en";

    return kh_pipeline_run(argv[1], lang) == KH_OK ? EXIT_SUCCESS
                                                   : EXIT_FAILURE;
}