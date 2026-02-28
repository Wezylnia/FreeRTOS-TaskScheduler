#ifndef JOB_LOADER_H
#define JOB_LOADER_H

#include "common.h"
#include <stddef.h>

/*
* "giris.txt" dosyasını okuyup görev listesini oluşturur.
* Format: <varış>, <öncelik>, <süre>
*/

size_t load_job_file(const char *path, job_control_block_t **out_jobs);

#endif