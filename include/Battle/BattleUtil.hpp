#pragma once

#include "global.h"
#include "types.h"

// Battle-overlay functions used across several battle files.

// Touch-rectangle test; sets *flag while the stylus stays inside.
u8 UpdateTouchMoveInRect(s32 x, s32 y, s32 width, s32 height, u16 minDistance, u8 *holdTimer);
// Distance between two points.
s32 PointDistance(s32 x1, s32 y1, s32 x2, s32 y2);
s32 TouchTurnAngle(s32 centerX, s32 centerY, s32 radius);
