#include "history.h"

#include <LittleFS.h>
#include <limits.h>
#include <math.h>
#include <string.h>

struct HistoryFileHeader {
  uint32_t magic;
  uint16_t version;
  uint16_t capacity;
  uint16_t count;
  uint16_t head;  // next write index
};

static HistorySample g_buf[kHistoryCapacity];
static uint16_t g_count = 0;
static uint16_t g_head = 0;
static bool g_dirty = false;
static SemaphoreHandle_t g_mutex = nullptr;

static int16_t toX10(float v) {
  if (isnan(v)) {
    return INT16_MIN;
  }
  float scaled = v * 10.0f;
  if (scaled > 32767.0f) {
    scaled = 32767.0f;
  }
  if (scaled < -32767.0f) {
    scaled = -32767.0f;
  }
  return (int16_t)lroundf(scaled);
}

static int16_t toIndex(float v) {
  if (isnan(v)) {
    return INT16_MIN;
  }
  float r = lroundf(v);
  if (r > 32767.0f) {
    r = 32767.0f;
  }
  if (r < -32767.0f) {
    r = -32767.0f;
  }
  return (int16_t)r;
}

static float fromX10(int16_t v) {
  if (v == INT16_MIN) {
    return NAN;
  }
  return v / 10.0f;
}

static float fromIndex(int16_t v) {
  if (v == INT16_MIN) {
    return NAN;
  }
  return (float)v;
}

static uint16_t oldestIndex() {
  if (g_count < kHistoryCapacity) {
    return 0;
  }
  return g_head;
}

bool historyBegin() {
  g_mutex = xSemaphoreCreateMutex();
  memset(g_buf, 0, sizeof(g_buf));
  g_count = 0;
  g_head = 0;
  g_dirty = false;

  // Partition label matches partitions.csv (`littlefs`)
  if (!LittleFS.begin(true, "/littlefs", 10, "littlefs")) {
    Serial.println("LittleFS mount failed");
    return false;
  }

  File f = LittleFS.open(kHistoryPath, "r");
  if (!f) {
    Serial.println("No history file yet");
    return true;
  }

  HistoryFileHeader hdr{};
  if (f.read((uint8_t *)&hdr, sizeof(hdr)) != sizeof(hdr) || hdr.magic != kHistoryMagic ||
      hdr.version != kHistoryVersion || hdr.capacity != kHistoryCapacity) {
    Serial.println("History file invalid, starting empty");
    f.close();
    return true;
  }

  uint16_t n = hdr.count;
  if (n > kHistoryCapacity) {
    n = kHistoryCapacity;
  }
  size_t want = (size_t)n * sizeof(HistorySample);
  // File stores samples in chronological order
  size_t got = f.read((uint8_t *)g_buf, want);
  f.close();
  if (got != want) {
    Serial.println("History file truncated, starting empty");
    memset(g_buf, 0, sizeof(g_buf));
    g_count = 0;
    g_head = 0;
    return true;
  }

  g_count = n;
  g_head = (n == kHistoryCapacity) ? 0 : n;
  Serial.printf("History restored: %u samples\n", g_count);
  return true;
}

void historyAdd(const SensorReadings &r, uint32_t unix_ts) {
  if (!r.valid) {
    return;
  }
  HistorySample s{};
  s.ts = unix_ts;
  s.pm1_x10 = toX10(r.pm1);
  s.pm25_x10 = toX10(r.pm25);
  s.pm4_x10 = toX10(r.pm4);
  s.pm10_x10 = toX10(r.pm10);
  s.rh_x10 = toX10(r.humidity);
  s.temp_x10 = toX10(r.temperature);
  s.voc = toIndex(r.voc);
  s.nox = toIndex(r.nox);

  xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_buf[g_head] = s;
  g_head = (uint16_t)((g_head + 1) % kHistoryCapacity);
  if (g_count < kHistoryCapacity) {
    g_count++;
  }
  g_dirty = true;
  xSemaphoreGive(g_mutex);
}

void historyFlush() {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  if (!g_dirty) {
    xSemaphoreGive(g_mutex);
    return;
  }

  HistoryFileHeader hdr{};
  hdr.magic = kHistoryMagic;
  hdr.version = kHistoryVersion;
  hdr.capacity = kHistoryCapacity;
  hdr.count = g_count;
  hdr.head = 0;

  File f = LittleFS.open(kHistoryPath, "w");
  if (!f) {
    xSemaphoreGive(g_mutex);
    Serial.println("History flush: open failed");
    return;
  }
  f.write((uint8_t *)&hdr, sizeof(hdr));

  uint16_t start = oldestIndex();
  for (uint16_t i = 0; i < g_count; i++) {
    uint16_t idx = (uint16_t)((start + i) % kHistoryCapacity);
    f.write((uint8_t *)&g_buf[idx], sizeof(HistorySample));
  }
  f.close();
  g_dirty = false;
  xSemaphoreGive(g_mutex);
  Serial.printf("History flushed: %u samples\n", hdr.count);
}

uint16_t historyCount() {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  uint16_t n = g_count;
  xSemaphoreGive(g_mutex);
  return n;
}

bool historyGet(uint16_t chronological_index, HistorySample &out) {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  if (chronological_index >= g_count) {
    xSemaphoreGive(g_mutex);
    return false;
  }
  uint16_t start = oldestIndex();
  uint16_t idx = (uint16_t)((start + chronological_index) % kHistoryCapacity);
  out = g_buf[idx];
  xSemaphoreGive(g_mutex);
  return true;
}

void historyCopySeries(uint8_t channel, float *dst, uint16_t max_n, uint16_t &out_n) {
  out_n = 0;
  if (!dst || max_n == 0) {
    return;
  }
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  uint16_t n = g_count;
  if (n > max_n) {
    n = max_n;
  }
  uint16_t start = oldestIndex();
  uint16_t skip = (g_count > n) ? (uint16_t)(g_count - n) : 0;
  for (uint16_t i = 0; i < n; i++) {
    uint16_t idx = (uint16_t)((start + skip + i) % kHistoryCapacity);
    const HistorySample &s = g_buf[idx];
    float v = NAN;
    switch (channel) {
      case 0:
        v = fromX10(s.pm1_x10);
        break;
      case 1:
        v = fromX10(s.pm25_x10);
        break;
      case 2:
        v = fromX10(s.pm4_x10);
        break;
      case 3:
        v = fromX10(s.pm10_x10);
        break;
      case 4:
        v = fromX10(s.rh_x10);
        break;
      case 5:
        v = fromX10(s.temp_x10);
        break;
      case 6:
        v = fromIndex(s.voc);
        break;
      case 7:
        v = fromIndex(s.nox);
        break;
      default:
        v = NAN;
        break;
    }
    dst[i] = v;
  }
  out_n = n;
  xSemaphoreGive(g_mutex);
}
