#include "job_worker.h"
#include "scheduler.h" // g_event_queue ve scheduler_current_time
#include "xtask.h"
#include "common.h"

/* Her iş için bir FreeRTOS görevi (Task) oluşturulur */
void job_worker_task(void *params) {
    job_control_block_t *job = (job_control_block_t *)params;

    for (;;) {
        // Task notification bekle
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (job->state == JOB_STATE_FINISHED) {
            break;
        }

        task_log_event(scheduler_current_time(),
                    job->task_number,
                    job->id,
                    job->priority,
                    job->remaining,
                    "yürütülüyor");

        vTaskDelay(pdMS_TO_TICKS(RUN_SLICE_MS));

        job->remaining--;
        job->total_runtime++;

        job_event_t event;
        event.job_id = job->id;

        if (job->remaining <= 0) {
            event.type = JOB_EVENT_COMPLETED;
        } else {
            event.type = JOB_EVENT_SLICE_DONE; // 1 saniyelik dilim bitti
        }

        // Global kuyruğa gönder
        xQueueSend(g_event_queue, &event, portMAX_DELAY);

        if (event.type != JOB_EVENT_SLICE_DONE) {
            break;
        }
    }

    job->state = JOB_STATE_FINISHED;
    vTaskDelete(NULL);
}