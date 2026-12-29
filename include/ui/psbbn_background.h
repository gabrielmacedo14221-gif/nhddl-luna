#ifndef LUNA_UI_PSBBN_BACKGROUND_H
#define LUNA_UI_PSBBN_BACKGROUND_H

#include <stdint.h>

typedef enum {
  PSBBN_LOOK_RENAVI,
  PSBBN_LOOK_CLASSIC,
  PSBBN_LOOK_NEXUS_ORIGINAL,
  PSBBN_LOOK_NEXUS_NEBULA,
  PSBBN_LOOK_NEXUS_ECLIPSE,
  PSBBN_LOOK_COUNT
} PsbbnBackgroundLook;

int psbbnBackgroundSetLook(int look);

/* Called by LUNA's shared library-background renderer. */
int psbbnBackgroundPrepare(void);
int psbbnBackgroundLastError(void);
void psbbnBackgroundDraw(uint32_t nowMs);
void psbbnBackgroundRelease(void);

/* Native equivalents of bg.sma's FADE, POOR/RICH and STRT messages. */
void psbbnBackgroundStart(uint32_t durationMs);
void psbbnBackgroundFade(float layer0Alpha, float layer1Alpha,
                         uint32_t durationMs);
void psbbnBackgroundSetLayout(int rich, uint32_t fadeOutMs,
                              uint32_t fadeInMs);
void psbbnBackgroundSetCloudPattern(int patternIndex);

#endif