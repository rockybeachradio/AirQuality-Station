#include "sys_info.h"

#include <LittleFS.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <string.h>

#include "esp_freertos_hooks.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static SysInfo g_info{};
static SemaphoreHandle_t g_mutex = nullptr;
static volatile uint32_t g_idle_hooks = 0;
static uint32_t g_last_idle_hooks = 0;
static uint32_t g_idle_hooks_peak = 1;
static uint32_t g_last_sample_ms = 0;
static uint32_t g_last_idle_runtime = 0;
static uint32_t g_last_total_runtime = 0;
static bool g_runtime_ok = false;
static bool g_have_runtime_sample = false;

static bool idleHook() {
  g_idle_hooks = g_idle_hooks + 1;
  return true;
}

static void lock() {
  if (g_mutex) {
    xSemaphoreTake(g_mutex, portMAX_DELAY);
  }
}

static void unlock() {
  if (g_mutex) {
    xSemaphoreGive(g_mutex);
  }
}

static float clampf(float v, float lo, float hi) {
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

static bool sampleRuntime(float &cpu_pct) {
#if configGENERATE_RUN_TIME_STATS
  UBaseType_t n = uxTaskGetNumberOfTasks();
  if (n == 0 || n > 40) {
    return false;
  }
  TaskStatus_t *tasks = (TaskStatus_t *)pvPortMalloc(n * sizeof(TaskStatus_t));
  if (!tasks) {
    return false;
  }
  uint32_t total = 0;
  n = uxTaskGetSystemState(tasks, n, &total);
  uint32_t idle = 0;
  bool found_idle = false;
  for (UBaseType_t i = 0; i < n; i++) {
    const char *name = tasks[i].pcTaskName;
    if (!name) {
      continue;
    }
    if (strcmp(name, "IDLE") == 0 || strcmp(name, "IDLE0") == 0) {
      idle += tasks[i].ulRunTimeCounter;
      found_idle = true;
    }
  }
  vPortFree(tasks);
  if (!found_idle || total == 0) {
    return false;
  }
  if (!g_have_runtime_sample) {
    g_last_idle_runtime = idle;
    g_last_total_runtime = total;
    g_have_runtime_sample = true;
    cpu_pct = 0;
    return true;
  }
  uint32_t idle_delta = idle - g_last_idle_runtime;
  uint32_t total_delta = total - g_last_total_runtime;
  g_last_idle_runtime = idle;
  g_last_total_runtime = total;
  if (total_delta < 1000) {
    return false;
  }
  if (idle_delta > total_delta) {
    idle_delta = total_delta;
  }
  cpu_pct = 100.0f * (1.0f - ((float)idle_delta / (float)total_delta));
  cpu_pct = clampf(cpu_pct, 0.0f, 100.0f);
  return true;
#else
  (void)cpu_pct;
  return false;
#endif
}

static float sampleIdleHookCpu() {
  uint32_t now_hooks = g_idle_hooks;
  uint32_t delta = now_hooks - g_last_idle_hooks;
  g_last_idle_hooks = now_hooks;
  if (delta > g_idle_hooks_peak) {
    g_idle_hooks_peak = delta;
  }
  if (g_idle_hooks_peak < 1) {
    return 0;
  }
  float idle_frac = (float)delta / (float)g_idle_hooks_peak;
  if (idle_frac > 1.0f) {
    idle_frac = 1.0f;
  }
  return clampf(100.0f * (1.0f - idle_frac), 0.0f, 100.0f);
}

static void fillMemory(SysInfo &s) {
  const uint32_t heap_total = ESP.getHeapSize();
  const uint32_t heap_free = ESP.getFreeHeap();
  const uint32_t heap_min_free = ESP.getMinFreeHeap();
  s.heap_total_kb = heap_total / 1024;
  s.heap_free_kb = heap_free / 1024;
  s.heap_min_free_kb = heap_min_free / 1024;
  s.heap_used_kb = (heap_total > heap_free) ? ((heap_total - heap_free) / 1024) : 0;
  s.heap_pct = heap_total ? (100.0f * (float)(heap_total - heap_free) / (float)heap_total) : 0;
  const uint32_t peak_used = (heap_total > heap_min_free) ? (heap_total - heap_min_free) : 0;
  s.heap_peak_pct = heap_total ? (100.0f * (float)peak_used / (float)heap_total) : 0;
  s.heap_pct = clampf(s.heap_pct, 0.0f, 100.0f);
  s.heap_peak_pct = clampf(s.heap_peak_pct, 0.0f, 100.0f);

  const uint32_t sketch = ESP.getSketchSize();
  const uint32_t free_sketch = ESP.getFreeSketchSpace();
  uint32_t slot = sketch + free_sketch;
  const esp_partition_t *part = esp_ota_get_running_partition();
  if (part && part->size > 0) {
    slot = part->size;
  }
  s.app_used_mb = sketch / (1024.0f * 1024.0f);
  s.app_total_mb = slot / (1024.0f * 1024.0f);
  s.app_pct = slot ? (100.0f * (float)sketch / (float)slot) : 0;
  s.app_pct = clampf(s.app_pct, 0.0f, 100.0f);

  const uint32_t fs_total = LittleFS.totalBytes();
  const uint32_t fs_used = LittleFS.usedBytes();
  s.fs_total_kb = fs_total / 1024.0f;
  s.fs_used_kb = fs_used / 1024.0f;
  s.fs_pct = fs_total ? (100.0f * (float)fs_used / (float)fs_total) : 0;
  s.fs_pct = clampf(s.fs_pct, 0.0f, 100.0f);
}

void sysInfoBegin() {
  g_mutex = xSemaphoreCreateMutex();
  memset(&g_info, 0, sizeof(g_info));
  g_last_sample_ms = millis();
  g_last_idle_hooks = 0;
  g_idle_hooks = 0;
  g_idle_hooks_peak = 1;
  if (!esp_register_freertos_idle_hook(idleHook)) {
    Serial.println("CPU idle hook registration failed");
  }
  float cpu = 0;
  g_runtime_ok = sampleRuntime(cpu);
  Serial.printf("CPU load source: %s\n", g_runtime_ok ? "FreeRTOS run-time stats" : "idle hook");
  fillMemory(g_info);
}

void sysInfoLoop() {
  const uint32_t now = millis();
  if ((now - g_last_sample_ms) < 1000) {
    return;
  }
  g_last_sample_ms = now;

  float cpu = 0;
  bool ok = false;
  if (g_runtime_ok) {
    ok = sampleRuntime(cpu);
  }
  if (!ok) {
    cpu = sampleIdleHookCpu();
  }

  lock();
  g_info.cpu_pct = cpu;
  if (cpu > g_info.cpu_peak_pct) {
    g_info.cpu_peak_pct = cpu;
  }
  fillMemory(g_info);
  unlock();
}

SysInfo sysInfoSnapshot() {
  lock();
  SysInfo copy = g_info;
  unlock();
  return copy;
}
