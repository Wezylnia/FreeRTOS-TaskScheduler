# ------------------------------------------------------------------
# 1. PLATFORM TESPITI VE DEGISKENLER
# ------------------------------------------------------------------

ifeq ($(OS),Windows_NT)
    # --- WINDOWS AYARLARI ---
    PLATFORM = windows
    CC       = gcc
    EXT      = .exe
    
    # Derleyici Bayraklari
    CFLAGS   = -Wall -O2 -DPROJ_WINDOWS
    LDFLAGS  = -lwinmm
    
    # Port Klasoru
    PORT_DIR = FreeRTOS/portable/MSVC-MingW
    
    # Include Yollari
    INCLUDES = -Iinclude -Isrc -IFreeRTOS/include -I$(PORT_DIR)

else
    # --- LINUX AYARLARI ---
    PLATFORM = linux
    CC       = gcc
    EXT      = 
    
    # Derleyici Bayraklari
    CFLAGS   = -Wall -O2 -pthread -D_GNU_SOURCE -DPROJ_LINUX
    LDFLAGS  = -pthread
    
    # Port Klasoru
    PORT_DIR = FreeRTOS/portable/ThirdParty/GCC/Posix
    
    # Include Yollari
    INCLUDES = -Iinclude -Isrc -IFreeRTOS/include -I$(PORT_DIR) -I$(PORT_DIR)/utils

endif

OBJ_DIR = lib/$(PLATFORM)
BIN_DIR = bin/$(PLATFORM)
TARGET  = $(BIN_DIR)/freertos_sim$(EXT)

OBJS = $(OBJ_DIR)/main.o \
       $(OBJ_DIR)/scheduler.o \
       $(OBJ_DIR)/xtask.o \
       $(OBJ_DIR)/job_queue.o \
       $(OBJ_DIR)/job_loader.o \
       $(OBJ_DIR)/job_worker.o \
       $(OBJ_DIR)/tasks.o \
       $(OBJ_DIR)/queue.o \
       $(OBJ_DIR)/list.o \
       $(OBJ_DIR)/timers.o \
       $(OBJ_DIR)/event_groups.o \
       $(OBJ_DIR)/stream_buffer.o \
       $(OBJ_DIR)/croutine.o \
       $(OBJ_DIR)/heap_4.o \
       $(OBJ_DIR)/port.o

ifeq ($(PLATFORM),linux)
    OBJS += $(OBJ_DIR)/wait_for_event.o
endif

all: directories $(TARGET)

# Linkleme (Birlestirme) Islemi
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Klasor Olusturma
directories:
ifeq ($(PLATFORM),windows)
	@if not exist "lib\windows" mkdir "lib\windows"
	@if not exist "bin\windows" mkdir "bin\windows"
else
	@mkdir -p lib/linux bin/linux
endif

$(OBJ_DIR)/main.o: src/main.c
	$(CC) $(CFLAGS) $(INCLUDES) -c src/main.c -o $(OBJ_DIR)/main.o

$(OBJ_DIR)/scheduler.o: src/scheduler.c
	$(CC) $(CFLAGS) $(INCLUDES) -c src/scheduler.c -o $(OBJ_DIR)/scheduler.o

$(OBJ_DIR)/xtask.o: src/xtask.c
	$(CC) $(CFLAGS) $(INCLUDES) -c src/xtask.c -o $(OBJ_DIR)/xtask.o

$(OBJ_DIR)/job_queue.o: src/job_queue.c
	$(CC) $(CFLAGS) $(INCLUDES) -c src/job_queue.c -o $(OBJ_DIR)/job_queue.o

$(OBJ_DIR)/job_loader.o: src/job_loader.c
	$(CC) $(CFLAGS) $(INCLUDES) -c src/job_loader.c -o $(OBJ_DIR)/job_loader.o

$(OBJ_DIR)/job_worker.o: src/job_worker.c
	$(CC) $(CFLAGS) $(INCLUDES) -c src/job_worker.c -o $(OBJ_DIR)/job_worker.o

$(OBJ_DIR)/tasks.o: FreeRTOS/tasks.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/tasks.c -o $(OBJ_DIR)/tasks.o

$(OBJ_DIR)/queue.o: FreeRTOS/queue.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/queue.c -o $(OBJ_DIR)/queue.o

$(OBJ_DIR)/list.o: FreeRTOS/list.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/list.c -o $(OBJ_DIR)/list.o

$(OBJ_DIR)/timers.o: FreeRTOS/timers.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/timers.c -o $(OBJ_DIR)/timers.o

$(OBJ_DIR)/event_groups.o: FreeRTOS/event_groups.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/event_groups.c -o $(OBJ_DIR)/event_groups.o

$(OBJ_DIR)/stream_buffer.o: FreeRTOS/stream_buffer.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/stream_buffer.c -o $(OBJ_DIR)/stream_buffer.o

$(OBJ_DIR)/croutine.o: FreeRTOS/croutine.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/croutine.c -o $(OBJ_DIR)/croutine.o

$(OBJ_DIR)/heap_4.o: FreeRTOS/portable/MemMang/heap_4.c
	$(CC) $(CFLAGS) $(INCLUDES) -c FreeRTOS/portable/MemMang/heap_4.c -o $(OBJ_DIR)/heap_4.o

$(OBJ_DIR)/port.o: $(PORT_DIR)/port.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $(PORT_DIR)/port.c -o $(OBJ_DIR)/port.o

# Sadece Linux'ta icin
$(OBJ_DIR)/wait_for_event.o: $(PORT_DIR)/utils/wait_for_event.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $(PORT_DIR)/utils/wait_for_event.c -o $(OBJ_DIR)/wait_for_event.o

clean:
ifeq ($(PLATFORM),windows)
	@if exist lib rmdir /s /q lib
	@if exist bin rmdir /s /q bin
else
	rm -rf lib bin
endif
	@echo Temizlendi.

.PHONY: all clean directories