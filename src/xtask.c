#include "xtask.h"
#include <stddef.h>
#include <stdio.h>  

// Her görev için rastgele renk şeması
static const char *const k_reset = "\x1b[0m";
static const char *const k_palette[] = {
    "\x1b[38;5;81m",  // cyan
    "\x1b[38;5;208m", // orange
    "\x1b[38;5;190m", // yellow
    "\x1b[38;5;118m", // green
    "\x1b[38;5;141m", // purple
    "\x1b[38;5;203m", // pink
    "\x1b[38;5;80m",  // teal
    "\x1b[38;5;214m"  // amber
};

static const char *color_for_task(int task_id) {
    size_t palette_len = sizeof(k_palette) / sizeof(k_palette[0]);

    if (palette_len == 0) return "";
    if (task_id < 0) task_id = 0;

    return k_palette[task_id % palette_len];
}

/* Log Formatı (zaman, task_id, öncelik, kalan süre, durum) */
void task_log_event(int sim_time,
                    int task_number,
                    int task_id,
                    int priority,
                    int remaining,
                    const char *state_label) {
    int color_key = (task_number > 0) ? task_number : task_id;
    const char *color = color_for_task(color_key);

    if (task_number > 0) {
        printf("%s%7.4f sn task%-3d ", color, (double)sim_time, task_number);
        printf("%s", state_label);
        int gorsel_uzunluk = 0;

        for (int i = 0; state_label[i] != '\0'; i++) {
            if ((state_label[i] & 0xC0) != 0x80) { //UTF-8 Mantigina gore
                gorsel_uzunluk++;
            }
        }

        int gereken_bosluk = 18 - gorsel_uzunluk;
        while ( gereken_bosluk-- > 0 ) printf(" ");

        printf("(id:%04d  öncelik:%d  kalan süre:%d sn)%s\n",
                task_id,
                priority,
                remaining,
                k_reset);
    }
}

void task_log_idle(int sim_time) {
    printf("%7.2f sn  -- Scheduler idle --\n", (double)sim_time);
}
