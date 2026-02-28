#ifndef JOB_QUEUE_H
#define JOB_QUEUE_H

#include "common.h"
#include <stdlib.h>

typedef struct {
    job_control_block_t **items;
    size_t capacity;
    size_t head;
    size_t size;
} job_queue_t; // Kuyruk veri yapısı

extern job_queue_t g_rt_queue; // Real Time Queue (FCFS)
extern job_queue_t g_fb_queues[USER_QUEUE_LEVELS]; // User Job Queues (Priority 1, 2, 3 - Geri Beslemeli)

void job_queue_init(job_queue_t *queue, size_t capacity);
void job_queue_free(job_queue_t *queue);
void job_queue_push(job_queue_t *queue, job_control_block_t *job);
job_control_block_t *job_queue_pop(job_queue_t *queue);
bool job_queue_empty(const job_queue_t *queue);

void enqueue_job(job_control_block_t *job);
void enqueue_realtime_job(job_control_block_t *job);
void enqueue_user_job(job_control_block_t *job);

#endif