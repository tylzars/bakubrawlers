#include "Battle/BattleBase.hpp"
#include "Battle/BattleUtil.hpp"

#include "Game/GameData.hpp"
#include "System/TouchManager.hpp"
#include "System/WirelessManager.hpp"

extern "C" s32 FX_Atan2Idx(s32 y, s32 x);

// Battle message of the communication buffer gSendMessage (the layout used by the battle).
struct BattleNetMessage {
    /* 00 */ u8 mType;
    /* 01 */ PAD(0x01, 0x04);
    /* 04 */ u16 mSide0Push[4];
    /* 0c */ u16 mSide1Push[4];
    /* 14 */ u16 mCardTriggers[2];
    /* 18 */ u8 mCardBlockEndHandle;
};

u8 UpdateTouchMoveInRect(s32 x, s32 y, s32 width, s32 height, u16 minDistance, u8 *holdTimer) {
    u8 hit = 0;
    if (TouchManager::Get().mDown == 0) {
        *holdTimer = 0;
        return 0;
    }
    s32 touchX = (s16) TouchManager::Get().mX;
    s32 touchY = (s16) TouchManager::Get().mY;
    s32 downX = TouchManager::Get().mPrevX;
    if (PointDistance(downX, TouchManager::Get().mPrevY, touchX, touchY) < minDistance) {
        if (*holdTimer != 0) {
            (*holdTimer)--;
            hit = 1;
        }
        return hit;
    }
    if (!TouchManager::Get().IsDownIn((s16) x, (s16) y, (s16) width, (s16) height)) {
        if (*holdTimer != 0) {
            (*holdTimer)--;
            hit = 1;
        }
        return hit;
    }
    *holdTimer = 5;
    return 1;
}

static u32 sTouchTicks;

s32 TouchTurnAngle(s32 centerX, s32 centerY, s32 radius) {
    s32 angle = 0;
    if (TouchManager::Get().mDown != 0) {
        sTouchTicks++;
    } else {
        sTouchTicks = 0;
    }
    if (sTouchTicks >= 2) {
        s32 dx = TouchManager::Get().mX - centerX;
        s32 dy = TouchManager::Get().mY - centerY;
        if (dx * dx + dy * dy <= radius * radius) {
            angle = FX_Atan2Idx(dy << 12, dx << 12);
            s32 startX = (u16) TouchManager::Get().mPrevX - centerX;
            angle -= FX_Atan2Idx(((u16) TouchManager::Get().mPrevY - centerY) << 12, startX << 12);
            if (angle > 0x8000) {
                angle -= 0x10000;
            } else if (angle < -0x8000) {
                angle += 0x10000;
            }
        } else {
            sTouchTicks = 0;
        }
    }
    return angle;
}
