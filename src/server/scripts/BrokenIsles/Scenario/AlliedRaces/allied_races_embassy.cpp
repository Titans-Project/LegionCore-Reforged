////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
////////////////////////////////////////////

/*
    Allied races: the embassies of Stormwind and Orgrimmar, where every recruitment begins.
    Arriving at the embassy with The Call for Allies starts the council: the ambassador's
    conversation with the allies' envoys, as on the official servers. The client has no area
    trigger there: the script starts it once the player has come through the door.
*/

#include "ScriptMgr.h"
#include "Conversation.h"
#include "ObjectMgr.h"
#include "Player.h"
#include <cmath>
#include <mutex>
#include <set>

namespace
{
    struct EmbassyCouncil
    {
        uint32 AreaID;
        uint32 QuestID;
        uint32 ConversationID;
        // where the council sits, and how close to it the player has come in through the door; no radius: on entering
        // the embassy area (the area reaches outside, in front of the door)
        float X, Y, Z;
        float Radius;
    };

    EmbassyCouncil const Councils[] =
    {
        // Stormwind Embassy: King Anduin Wrynn, High Exarch Turalyon, Alleria Windrunner. The door is 17.4 yards from
        // Anduin's place at the table
        { 9171, 49929, 5861, -8151.26f, 818.19f, 76.07f, 17.0f },
        // Orgrimmar Embassy: Lady Sylvanas Windrunner and the Horde's envoys
        { 9022, 49930, 5704, 0.0f, 0.0f, 0.0f, 0.0f },
    };
}

class player_allied_races_embassy : public PlayerScript
{
public:
    player_allied_races_embassy() : PlayerScript("player_allied_races_embassy") { }

    void OnUpdateArea(Player* player, uint32 newArea) override
    {
        for (EmbassyCouncil const& council : Councils)
            if (council.AreaID == newArea && !council.Radius)
                TryStartCouncil(player, council);
    }

    // the council starts once the player has come through the door
    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        uint32 areaId = player->GetCurrentAreaID();
        for (EmbassyCouncil const& council : Councils)
            if (council.Radius && council.AreaID == areaId && player->GetExactDist2d(council.X, council.Y) <= council.Radius
                && std::fabs(player->GetPositionZ() - council.Z) < 5.0f)
                TryStartCouncil(player, council);
    }

private:
    void TryStartCouncil(Player* player, EmbassyCouncil const& council)
    {
        if (player->GetSession()->PlayerLoading())
            return;

        // the quest has no objective: it is complete as soon as it is taken
        QuestStatus status = player->GetQuestStatus(council.QuestID);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return;

        // once per character: walking out and back in before handing the quest in does not start it again
        {
            std::lock_guard<std::mutex> guard(_lock);
            if (!_heard.insert(player->GetGUID().GetCounter()).second)
                return;
        }

        Position pos = player->GetPosition();
        auto conversation = new Conversation;
        if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), council.ConversationID, player, nullptr, pos))
            delete conversation;
    }

    // map threads update their players at the same time
    std::mutex _lock;
    std::set<ObjectGuid::LowType> _heard;
};

void AddSC_allied_races_embassy()
{
    new player_allied_races_embassy();
}
