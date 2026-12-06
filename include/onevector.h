#ifndef ONEVECTOR_H
#define ONEVECTOR_H

#include "common.h"

/*
 * A static {1, 1, 1} vector from a header the game-logic TUs include (the egs* engine
 * files and main/path/sprite/los/collision/gtegeo/text/friendly/snddrv do not): cc1
 * emits even an unreferenced static const where it is defined, so every including TU
 * starts its .rdata with a copy. Only gamecam.c reads it.
 */
static const VECTOR32 mOneVector = { 1, 1, 1, 0 };

#endif /* ONEVECTOR_H */
