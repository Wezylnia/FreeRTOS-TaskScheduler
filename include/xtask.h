#ifndef XTASK_H
#define XTASK_H

/* Çıktı formatına (renkli ve detaylı) uygun loglama yapar. */ 
void task_log_event(int sim_time,
                    int task_number,
                    int task_id,
                    int priority,
                    int remaining,
                    const char *state_label);

void task_log_idle(int sim_time);

#endif // XTASK_H


