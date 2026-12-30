#include "Battle/BattleBase.hpp"
#include "Battle/BattleUtil.hpp"

#include "Game/GameData.hpp"
#include "System/TouchManager.hpp"
#include "System/WirelessManager.hpp"

// Battle message of the communication buffer gSendMessage (the layout used by the battle).
struct BattleNetMessage {
    /* 00 */ u8 mType;
    /* 01 */ PAD(0x01, 0x04);
    /* 04 */ u16 mSide0Push[4];
    /* 0c */ u16 mSide1Push[4];
    /* 14 */ u16 mCardTriggers[2];
    /* 18 */ u8 mCardBlockEndHandle;
};

IBattle::IBattle() {}

IBattle::~IBattle() {}

void WriteNetMessage(BattleBase *scene, u16 *side0Push, u16 *side1Push, u16 *cardTriggers, u8 cardBlockEndHandle) {
    BattleNetMessage *msg = (BattleNetMessage *) &gSendMessage;
    msg->mType = 0xe;
    msg->mSide0Push[0] = side0Push[0];
    msg->mSide0Push[1] = side0Push[1];
    msg->mSide0Push[2] = side0Push[2];
    msg->mSide0Push[3] = side0Push[3];
    msg->mSide1Push[0] = side1Push[0];
    msg->mSide1Push[1] = side1Push[1];
    msg->mSide1Push[2] = side1Push[2];
    msg->mSide1Push[3] = side1Push[3];
    msg->mCardTriggers[0] = cardTriggers[0];
    msg->mCardTriggers[1] = cardTriggers[1];
    msg->mCardTriggers[0] = cardTriggers[0];
    msg->mCardTriggers[1] = cardTriggers[1];
    msg->mCardBlockEndHandle = cardBlockEndHandle;
}

void ApplyNetMessages(BattleBase *scene) {
    u8 i = 0;
    u32 count = WirelessManager::Get().GetRecvBlockCount();
    u16 side0Push[4] = {0, 0, 0, 0};
    u16 side1Push[4] = {0, 0, 0, 0};
    u16 cardTriggers[2] = {0, 0};
    u8 cardBlockEndHandle = 0;
    BattlePlayerList *list = gGameData.mBattlePlayers;
    do {
        BattlePlayer *player = list->mPlayers[i];
        if (player->mMsg.mType != 0xe) {
            break;
        }
        BattlePlayerMessage *msg = &player->mMsg;
        side0Push[i] = msg->mSide0PushOrPick[i];
        side1Push[i] = msg->mSide1Push[i];
        if (msg->mSide0CardTrigger != 0) {
            cardTriggers[0] = msg->mSide0CardTrigger;
        } else if (msg->mSide1CardTrigger != 0) {
            cardTriggers[1] = msg->mSide1CardTrigger;
        }
        if (msg->mCardBlockEndHandle != 0) {
            cardBlockEndHandle = msg->mCardBlockEndHandle;
        }
        i++;
    } while (i < count);
    scene->RollHelpersForCard(side0Push, side1Push, cardTriggers);
    scene->ApplySidePlayersFromMessages(side0Push, side1Push);
    scene->UpdateSlotsFromMessages(side0Push, side1Push, cardTriggers, &cardBlockEndHandle);
    if (cardBlockEndHandle != 0) {
        scene->EndCardBlock((u8) (cardBlockEndHandle - 1));
    }
    scene->TryStartCardSequenceFromMessages(cardTriggers);
    scene->PushSideFromMessages(0, side0Push);
    scene->PushSideFromMessages(1, side1Push);
}
