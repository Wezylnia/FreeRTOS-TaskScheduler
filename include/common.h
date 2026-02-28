#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define MAX_LINE_LENGTH 128
#define AUTO_TERMINATE_LIMIT 20 // Görevler zaman aşımına uğrarsa 20 sn sonra sonlanmalı.
#define RUN_SLICE_MS 1000 // Dağıtıcının zamanlama kuantumu 1 saniyedir.

#define REALTIME_PRIORITY_LEVEL 0 // Gerçek zamanlı görevler (Öncelik 0)
#define USER_PRIORITY_LOWEST 3  // Kullanıcı zamanlı görevler (Öncelik 3)

#define USER_QUEUE_LEVELS 3 //3 seviyeli geri beslemeli kuyruk sayısı

typedef enum {
    JOB_CLASS_REALTIME = 0,
    JOB_CLASS_USER
} job_class_t;

typedef enum {  
    JOB_STATE_WAITING = 0,
    JOB_STATE_READY,
    JOB_STATE_RUNNING,
    JOB_STATE_SUSPENDED,
    JOB_STATE_FINISHED
} job_state_t; // Görevin anlık durumu

typedef enum {
    JOB_EVENT_SLICE_DONE = 0,
    JOB_EVENT_COMPLETED,
    JOB_EVENT_TIMEOUT
} job_event_type_t;

typedef struct {
    int job_id;
    job_event_type_t type;
} job_event_t;

typedef struct {
    int id;
    int task_number;  // Çalışma sırasına göre atanan görev numarası (task1, task2, ...)
    int arrival;
    int priority;   // Toplam çalışma süresi
    int duration;
    int remaining;
    int current_queue;
    int total_runtime;
    int times_started;
    int last_run_time;        // Son çalışma zamanı
    int last_suspended_time;  // Aralıksız askıya alınma zamanı (-1 = askıda değil)
    job_class_t kind;   // Runtime - User
    job_state_t state;
    TaskHandle_t task_handle; // FreeRTOS görev tutucusu
} job_control_block_t; // Görev özelliklerini tutan ana yapı


#endif
