/* Minimal esp_log.h shim mapping to stdout */
#ifndef ESP_LOG_H
#define ESP_LOG_H

#include <stdio.h>
#include <stdarg.h>

#define ESP_LOGI(tag, fmt, ...) do { printf("[I] %s: " fmt "\n", tag, ##__VA_ARGS__); fflush(stdout); } while(0)
#define ESP_LOGD(tag, fmt, ...) do { printf("[D] %s: " fmt "\n", tag, ##__VA_ARGS__); fflush(stdout); } while(0)
#define ESP_LOGE(tag, fmt, ...) do { fprintf(stderr, "[E] %s: " fmt "\n", tag, ##__VA_ARGS__); fflush(stderr); } while(0)
#define ESP_LOGW(tag, fmt, ...) do { printf("[W] %s: " fmt "\n", tag, ##__VA_ARGS__); fflush(stdout); } while(0)

#endif
