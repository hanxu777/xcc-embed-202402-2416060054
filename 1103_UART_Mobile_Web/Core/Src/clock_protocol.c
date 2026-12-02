#include <stdint.h>
/* Kept independent of HAL so the exact firmware validation can run on a host. */
int Clock_Valid(const uint8_t p[7]) {
    static const uint8_t days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (p[0] > 99 || p[1] < 1 || p[1] > 12 || p[3] < 1 || p[3] > 7 ||
        p[4] > 23 || p[5] > 59 || p[6] > 59) return 0;
    int year = 2000 + p[0];
    int max = days[p[1] - 1];
    if (p[1] == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) max++;
    return p[2] >= 1 && p[2] <= max;
}
