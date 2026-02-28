#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stddef.h>
#include "xtask.h"
#include "common.h"
#include "job_queue.h"

/* Görevlerden gelen olayları (Sonlandı, zaman asımı vb.) dinleyen kuyruk */
extern QueueHandle_t g_event_queue;

void scheduler_run(const char *job_file_path);
int scheduler_current_time(void);

#endif // SCHEDULER_H