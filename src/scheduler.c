#include "scheduler.h"
#include "xtask.h"
#include "job_loader.h" 
#include "job_worker.h" 

/* Global Değişkenler */
static job_control_block_t *g_jobs = NULL;
static size_t g_job_count = 0;
static size_t g_completed_jobs = 0;
static size_t g_user_suspends = 0;
static size_t g_auto_terminated = 0;
static size_t g_next_arrival_index = 0;
static int g_sim_time = 0;
static int g_next_task_number = 1;  // İlk çalıştırılan görev task1 olacak

QueueHandle_t g_event_queue = NULL;

/* Fonksiyon Prototipleri */
static void scheduler_task(void *params);
static job_control_block_t *schedule_fcfs(void);
static job_control_block_t *schedule_multilevel_feedback(void);
static job_control_block_t *schedule_next_job(void);
static void apply_round_robin(job_control_block_t *job);
static BaseType_t start_job_task(job_control_block_t *job);
static UBaseType_t map_priority_to_freertos(int priority);
static void cleanup_scheduler(void);
static void check_queue_timeouts(void);

int scheduler_current_time(void) {
    return g_sim_time;
}

/*İlk Gelen İlk Çalışır (FCFS) - Real Time Queue*/
static job_control_block_t *schedule_fcfs(void) {
    if (job_queue_empty(&g_rt_queue)) return NULL;
    return job_queue_pop(&g_rt_queue);
}

/* Çok Seviyeli Geri Beslemeli Kuyruk (Multilevel Feedback) */
static job_control_block_t *schedule_multilevel_feedback(void) {
    for (int level = 0; level < USER_QUEUE_LEVELS; ++level) {
        if (!job_queue_empty(&g_fb_queues[level])) {
            return job_queue_pop(&g_fb_queues[level]);
        }
    }
    return NULL;
}

/* Timeout job'ları id'ye göre karşılaştırma */
static int compare_jobs_by_id(const void *a, const void *b) {
    const job_control_block_t *job_a = *(const job_control_block_t **)a;
    const job_control_block_t *job_b = *(const job_control_block_t **)b;
    return job_a->id - job_b->id;
}

/* Kuyruklardaki görevlerin timeout kontrolü
 * Bir görev 20 saniye boyunca hiç çalışamazsa zaman aşımına uğrar
 */
static void check_queue_timeouts(void) {
    job_control_block_t **timed_out_jobs = (job_control_block_t **)malloc(g_job_count * sizeof(job_control_block_t*));
    if (!timed_out_jobs) return;
    
    size_t timed_out_count = 0;
    
    /* RT kuyruğunu kontrol et */
    {
        job_queue_t *queue = &g_rt_queue;
        size_t original_size = queue->size;
        
        for (size_t i = 0; i < original_size; ++i) {
            job_control_block_t *job = job_queue_pop(queue);
            if (!job) continue;
            
            // Son çalışmadan bu yana 20 saniye geçmiş mi?
            if ((g_sim_time - job->last_run_time) >= AUTO_TERMINATE_LIMIT) {
                timed_out_jobs[timed_out_count++] = job;
            } else {
                // Timeout olmadı, kuyruğa geri ekle
                job_queue_push(queue, job);
            }
        }
    }
    
    /* Feedback kuyrukları kontrol et. */
    for (int level = 0; level < USER_QUEUE_LEVELS; ++level) {
        job_queue_t *queue = &g_fb_queues[level];
        size_t original_size = queue->size;
        
        for (size_t i = 0; i < original_size; ++i) {
            job_control_block_t *job = job_queue_pop(queue);
            if (!job) continue;
            
            // Son çalışmadan bu yana 20 saniye geçmiş mi?
            if ((g_sim_time - job->last_run_time) >= AUTO_TERMINATE_LIMIT) {
                timed_out_jobs[timed_out_count++] = job;
            } else {
                // Timeout olmadı, kuyruğa geri ekle
                job_queue_push(queue, job);
            }
        }
    }
    
    // Zaman aşımına uğrayan jobları id'ye göre sırala
    if (timed_out_count > 0) {
        qsort(timed_out_jobs, timed_out_count, sizeof(job_control_block_t*), compare_jobs_by_id);
        
        // Sırayla isim ata ve logla
        for (size_t i = 0; i < timed_out_count; ++i) {
            job_control_block_t *job = timed_out_jobs[i];
            
            // Hiç çalışmadıysa task_number ata
            if (job->task_number == 0) {
                job->task_number = g_next_task_number++;
            }
            task_log_event(g_sim_time, job->task_number, job->id, job->priority, job->remaining, "zaman aşımı");
            g_auto_terminated++;
            g_completed_jobs++;
            job->state = JOB_STATE_FINISHED;
            if (job->task_handle) {
                vTaskDelete(job->task_handle);
                job->task_handle = NULL;
            }
        }
    }
    
    free(timed_out_jobs);
}

static job_control_block_t *schedule_next_job(void) {
    job_control_block_t *job = schedule_fcfs();
    if (job) return job;
    return schedule_multilevel_feedback();
}

/* Öncelik Düşürme ve Askıya Alma */
static void apply_round_robin(job_control_block_t *job) {
    if (!job || job->kind != JOB_CLASS_USER) return;

    g_user_suspends++;
    
    // Öncelik düşürme (mümkünse)
    if (job->current_queue < USER_QUEUE_LEVELS - 1) 
        job->current_queue++;
    
    // Görevi askıya al (last_run_time zaten çalışırken güncellendi)
    job->state = JOB_STATE_SUSPENDED;

    char label[32];
    snprintf(label, sizeof(label), "askıya al -> Q%d", job->current_queue + 1);
    task_log_event(g_sim_time, job->task_number, job->id, job->priority, job->remaining, label);

    enqueue_user_job(job);
}

/* FreeRTOS öncelikleri ile Simülasyon önceliklerini eşle. */
static UBaseType_t map_priority_to_freertos(int scheduler_priority) {
    if (scheduler_priority == REALTIME_PRIORITY_LEVEL) {
        return (UBaseType_t)(configMAX_PRIORITIES - 1);
    }

    int level = scheduler_priority;
    if (level < 1) level = 1;
    if (level > USER_PRIORITY_LOWEST) level = USER_PRIORITY_LOWEST;

    int base = (int)configMAX_PRIORITIES - 2;
    int prio = base - (level - 1);
    if (prio < 1) prio = 1;
    return (UBaseType_t)prio;
}

static BaseType_t start_job_task(job_control_block_t *job) {
    char name[configMAX_TASK_NAME_LEN];
    // Task number henüz atanmadıysa geçici isim ver, çalışırken gerçek isim alacak
    if (job->task_number == 0) {
        snprintf(name, sizeof(name), "JOB%02d", job->id);
    } else {
        snprintf(name, sizeof(name), "task%d", job->task_number);
    }

    UBaseType_t freertos_priority = map_priority_to_freertos(job->priority);
    BaseType_t result = xTaskCreate(job_worker_task,
                                    name,
                                    configMINIMAL_STACK_SIZE * 2,
                                    job,
                                    freertos_priority,
                                    &job->task_handle);

    if (result == pdPASS) {
        job->state = JOB_STATE_READY;
    }
    return result;
}

/* Varış zamanı gelen görevleri başlat. */
static void process_arrivals(void) {
    while (g_next_arrival_index < g_job_count &&
           g_jobs[g_next_arrival_index].arrival <= g_sim_time) {
        job_control_block_t *job = &g_jobs[g_next_arrival_index];
        if (job->state == JOB_STATE_WAITING) {
            if (start_job_task(job) != pdPASS) {
                task_log_event(g_sim_time, job->task_number, job->id, job->priority, job->remaining, "CREATE-FAIL");
                job->state = JOB_STATE_FINISHED;
                g_completed_jobs++;
                g_next_arrival_index++;
                continue;
            }
            enqueue_job(job);
        }
        g_next_arrival_index++;
    }
}

/* Ana Scheduler Döngüsü */
static void scheduler_task(void *params) {
    (void)params;
    job_queue_init(&g_rt_queue, g_job_count + 1);
    for (int i = 0; i < USER_QUEUE_LEVELS; ++i) {
        job_queue_init(&g_fb_queues[i], g_job_count + 1);
    }

    job_control_block_t *active_job = NULL;

    while (g_completed_jobs < g_job_count) {
        process_arrivals();
        
        // Kuyruklardaki askıya alınmış görevlerin timeout kontrolü
        check_queue_timeouts();

        // RT görevi varsa, düşük öncelikli görevi kes 
        if(active_job && active_job->kind == JOB_CLASS_USER && !job_queue_empty(&g_rt_queue)) {
            task_log_event(g_sim_time, active_job->task_number, active_job->id, active_job->priority, active_job->remaining, "öncelik kesmesi");
            
            // Askıya alma durumu
            active_job->state = JOB_STATE_SUSPENDED;
            
            enqueue_user_job(active_job);
            active_job = NULL;
        }

        if (!active_job) {
            active_job = schedule_next_job();
            if (active_job) {
                const char *state = (active_job->times_started == 0) ? "başladı" : "devam";
                
                // İlk kez çalışıyorsa task_number ata
                if (active_job->times_started == 0 && active_job->task_number == 0) {
                    active_job->task_number = g_next_task_number++;
                }
                
                active_job->times_started++;
                active_job->state = JOB_STATE_RUNNING;
                task_log_event(g_sim_time, active_job->task_number, active_job->id, active_job->priority, active_job->remaining, state);
            }
        }
    
        if (!active_job) {
            task_log_idle(g_sim_time);
            g_sim_time++;
            vTaskDelay(pdMS_TO_TICKS(RUN_SLICE_MS));
            continue;
        }

        // Seçilen görevi uyandır
        xTaskNotifyGive(active_job->task_handle);

        job_event_t event;
        if (xQueueReceive(g_event_queue, &event, portMAX_DELAY) == pdPASS) {
            // Worker 1 saniye çalıştı, zamanı artır
            g_sim_time++;
            
            if (event.job_id != active_job->id) {
                task_log_event(g_sim_time, 0, event.job_id, 0, 0, "EVENT-MISMATCH");
            } else {
                // Görev 1 sn çalıştı, son çalışma zamanını güncelle
                active_job->last_run_time = g_sim_time;
               
                if (event.type == JOB_EVENT_COMPLETED) {
                    // Güvenlik kontrolü: task_number yoksa ata
                    if (active_job->task_number == 0) {
                        active_job->task_number = g_next_task_number++;
                    }
                    task_log_event(g_sim_time, active_job->task_number, active_job->id, active_job->priority, 0, "sonlandı");
                    g_completed_jobs++;
                    active_job->state = JOB_STATE_FINISHED;
                    active_job = NULL;
                }else {
                    if (active_job->kind == JOB_CLASS_REALTIME) {
                        // RT devam
                    } else {
                        apply_round_robin(active_job);
                        active_job = NULL;
                    }
                }
            }
        }
    }

    // İstatistikler    
    printf("\n===== Simülasyon Özeti =====\n");
    printf("Toplam görev: %u\n", (unsigned)g_job_count);
    printf("Kullanıcı görevi askıya alma sayısı: %u\n", (unsigned)g_user_suspends);
    printf("Otomatik sonlandırılan görevler: %u\n", (unsigned)g_auto_terminated);
    printf("Toplam simülasyon süresi: %d saniye\n", g_sim_time);

    exit(0);
}

static void cleanup_scheduler(void) {
    if (g_event_queue) {
        vQueueDelete(g_event_queue);
        g_event_queue = NULL;
    }
    job_queue_free(&g_rt_queue);
    for (int i = 0; i < USER_QUEUE_LEVELS; ++i) {
        job_queue_free(&g_fb_queues[i]);
    }
    
    free(g_jobs);
    g_jobs = NULL;
    g_job_count = 0;
    g_completed_jobs = 0;
    g_user_suspends = 0;
    g_auto_terminated = 0;
    g_sim_time = 0;
    g_next_arrival_index = 0;
}

void scheduler_run(const char *job_file_path) {
    if (!job_file_path) {
        fprintf(stderr, "Görev listesi yolu belirtilmedi.\n");
        return;
    }

    g_jobs = NULL;
    g_job_count = load_job_file(job_file_path, &g_jobs);
    
    if (g_job_count == 0 || !g_jobs) {
        fprintf(stderr, "Geçerli görev bulunamadı.\n");
        cleanup_scheduler();
        return;
    }

    g_event_queue = xQueueCreate((UBaseType_t)(g_job_count * 2 + 4), sizeof(job_event_t));
    if (!g_event_queue) {
        fprintf(stderr, "Olay kuyruğu oluşturulamadı.\n");
        cleanup_scheduler();
        return;
    }

    BaseType_t result = xTaskCreate(scheduler_task,
                                    "SCHED",
                                    configMINIMAL_STACK_SIZE * 4,
                                    NULL,
                                    configMAX_PRIORITIES - 2,
                                    NULL);

    if (result != pdPASS) {
        fprintf(stderr, "Scheduler görevi oluşturulamadı.\n");
        cleanup_scheduler();
        return;
    }

    vTaskStartScheduler();
    cleanup_scheduler();
}

void vAssertCalled(const char *file, int line) {
    taskDISABLE_INTERRUPTS();
    fprintf(stderr, "ASSERT: %s:%d\n", file, line);
    abort();
}