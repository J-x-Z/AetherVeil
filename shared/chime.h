// SPDX-License-Identifier: MIT
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
extern float loom_chime(double secondWithinHour);
#ifdef __cplusplus
}
#endif
#ifdef _WIN32
static inline double avLocalHour(void){
    SYSTEMTIME now;GetLocalTime(&now);
    return now.wMinute*60.+now.wSecond+now.wMilliseconds*.001;
}
#else
#include <time.h>
static inline double avLocalHour(void){
    struct timespec now;
    struct tm local;
    if(clock_gettime(CLOCK_REALTIME,&now)!=0||!localtime_r(&now.tv_sec,&local))return -1.;
    return 60.*local.tm_min+local.tm_sec+now.tv_nsec*1e-9;
}
#endif
