#include "job_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_jobs(const void *lhs, const void *rhs) {
    const job_control_block_t *a = (const job_control_block_t *)lhs;
    const job_control_block_t *b = (const job_control_block_t *)rhs;

    if (a->arrival != b->arrival) {
        return a->arrival - b->arrival;
    }

    // Aynı geliş zamanında txt'deki sıraya göre
    return a->id - b->id;
}

/* Görev Listesi (giris.txt) okuma ve ayrıştırma işlemi */
size_t load_job_file(const char *path, job_control_block_t **out_jobs) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "Job list '%s' açılamadı.\n", path);
        return 0;
    }

    size_t capacity = 32;
    size_t count = 0;
    job_control_block_t *jobs = (job_control_block_t *)calloc(capacity, sizeof(job_control_block_t));
    char line[MAX_LINE_LENGTH];

    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\0' || line[0] == '\n' || line[0] == '#') continue;

        int arrival = 0, priority = 0, duration = 0;
        // Format: <varış>, <öncelik>, <süre>
        if (sscanf(line, " %d , %d , %d", &arrival, &priority, &duration) != 3) continue;

        if (capacity == count) {
            capacity *= 2;
            jobs = (job_control_block_t *)realloc(jobs, capacity * sizeof(job_control_block_t));
        }

        job_control_block_t *job = &jobs[count];
        job->id = (int)count;
        job->task_number = 0;  // qsort sonrası geliş sırasına göre atanacak
        job->arrival = arrival;
        job->priority = priority;
        job->duration = duration;
        job->remaining = duration; // Kalan süre takibi
        job->total_runtime = 0;
        job->times_started = 0;
        job->last_run_time = arrival;  // Varış zamanından itibaren sayaç başlar
        job->state = JOB_STATE_WAITING;
        job->task_handle = NULL;

        // Kuyruk atama (0: RealTime, 1-3: User/Feedback)
        job->current_queue = (priority <= 0) ? 0 : priority - 1;
        if (priority == REALTIME_PRIORITY_LEVEL) {
            job->kind = JOB_CLASS_REALTIME;
            job->current_queue = 0;
        } else {
            job->kind = JOB_CLASS_USER;
            // Kullanıcı görevleri uygun kuyruk seviyesine atanır
            if (job->current_queue < 0) job->current_queue = 0;
            if (job->current_queue >= USER_QUEUE_LEVELS) job->current_queue = USER_QUEUE_LEVELS - 1;
        }
        count++;
    }
    fclose(fp);
    qsort(jobs, count, sizeof(job_control_block_t), compare_jobs);
    
    *out_jobs = jobs;
    return count;
}
