/* Minimal esp_timer_get_time shim using POSIX clock */
#include <sys/time.h>
#include <stdint.h>

uint64_t esp_timer_get_time(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}
