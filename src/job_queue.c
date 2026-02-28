#include "job_queue.h"

/* Ayrık kuyruk yapıları (RT Queue ve Feedback Queues) */ 
job_queue_t g_rt_queue;
job_queue_t g_fb_queues[USER_QUEUE_LEVELS];

void job_queue_init(job_queue_t *queue, size_t capacity) {
    queue->capacity = capacity > 0 ? capacity : 1;
    queue->items = (job_control_block_t **)calloc(queue->capacity, sizeof(job_control_block_t *));
    queue->head = 0;
    queue->size = 0;
}

void job_queue_free(job_queue_t *queue) {
    free(queue->items);
    queue->items = NULL;
    queue->capacity = 0;
    queue->head = 0;
    queue->size = 0;
}

/* Kuyruk dolarsa kapasiteyi dinamik artır */
static void job_queue_grow(job_queue_t *queue) {
    size_t new_capacity = queue->capacity * 2;
    job_control_block_t **new_items = (job_control_block_t **)calloc(new_capacity, sizeof(job_control_block_t *));
    for (size_t i = 0; i < queue->size; ++i) {
        size_t idx = (queue->head + i) % queue->capacity;
        new_items[i] = queue->items[idx];
    }

    free(queue->items);
    queue->items = new_items;
    queue->capacity = new_capacity;
    queue->head = 0;
}

void job_queue_push(job_queue_t *queue, job_control_block_t *job) {
    if (queue->size == queue->capacity) {
        job_queue_grow(queue);
    }

    size_t tail = (queue->head + queue->size) % queue->capacity;
    queue->items[tail] = job;
    queue->size++;
}

job_control_block_t *job_queue_pop(job_queue_t *queue) {
    if (queue->size == 0) {
        return NULL;
    }

    job_control_block_t *job = queue->items[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->size--;
    return job;
}

bool job_queue_empty(const job_queue_t *queue) {
    return queue->size == 0;
}

// Görevi türüne göre uygun kuyruğa sevk etme
void enqueue_job(job_control_block_t *job) {
    if (job->kind == JOB_CLASS_REALTIME) {
        enqueue_realtime_job(job);
    } else {
        enqueue_user_job(job);
    }
}

void enqueue_realtime_job(job_control_block_t *job) {
    if (job->kind == JOB_CLASS_REALTIME) {
        job_queue_push(&g_rt_queue, job);
    }
}

void enqueue_user_job(job_control_block_t *job) {
    if (job->kind == JOB_CLASS_USER) {
        int index = job->current_queue;
        if (index < 0) {
            index = 0;
        }
        if (index >= USER_QUEUE_LEVELS) {
            index = USER_QUEUE_LEVELS - 1;
        }
        // Geri beslemeli kuyruğa ekle (Feedback Queue)
        job_queue_push(&g_fb_queues[index], job);
    }
}