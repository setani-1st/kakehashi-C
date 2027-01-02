#include <stdlib.h>
#include "controller/pipeline.h"
#include "view/cli_view.h"
#include <string.h>

int main(int argc, char **argv)
{
    int fake = argc > 1 && strcmp(argv[1], "--fake") == 0;
    int first = fake ? 2 : 1;

    if (argc - first < 1 || argc - first > 2) {
        kh_view_usage(argv[0]);
        return EXIT_FAILURE;
    }
    const char *lang = argc - first == 2 ? argv[first + 1] : "en";

    return kh_pipeline_run(argv[first], lang, fake) == KH_OK ? EXIT_SUCCESS
                                                            : EXIT_FAILURE;
}