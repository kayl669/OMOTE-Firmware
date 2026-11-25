#pragma once

#if (ENABLE_OTA == 1)
typedef void (*tOtaStartCallback)(void);
typedef void (*tOtaProgressCallback)(int pct);  // 0-100, or -1 for error

void init_ota_HAL(void);
void ota_loop_HAL(void);
#endif
