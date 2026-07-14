#ifndef MGBA_UTIL_ALS_H
#define MGBA_UTIL_ALS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool mALSHasSensor(void);
int mALSReadLevel(void); // Returns 0-15

#ifdef __cplusplus
}
#endif

#endif
