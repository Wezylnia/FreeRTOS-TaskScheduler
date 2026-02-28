#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "scheduler.h"

static void print_usage(const char *program) {
    fprintf(stderr, "Kullanım: %s <gorev_dosyasi>\n", program ? program : "freertos_sim");
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    // Windows konsolunda UTF-8 desteği
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    if (argc < 2) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    const char *job_file = argv[1];
    scheduler_run(job_file);
    return EXIT_SUCCESS;
}