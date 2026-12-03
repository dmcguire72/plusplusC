#ifndef PUB_DEFINES_H
#define PUB_DEFINES_H

#include <def.h>

#define GR_KEY_NONE (-1)

typedef i64 (*LoadHighScoreCallback)(void *context);
typedef void (*GameOverCallback)(void *context, i64 score);

enum
{
    GR_SCAN_UP    = 1,
    GR_SCAN_DOWN  = 2,
    GR_SCAN_RIGHT = 3,
    GR_SCAN_LEFT  = 4,
    GR_SCAN_ESC   = 0x17
};

#endif /* PUB_DEFINES_H */