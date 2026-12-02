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
    trigger there, so the embassy area itself starts it.
*/

#include "ScriptMgr.h"
#include "Conversation.h"
#include "ObjectMgr.h"
#include "Player.h"
#include <mutex>
#include <set>

namespace
{
    struct EmbassyCouncil
    {
        uint32 AreaID;
        uint32 QuestID;
        uint32 ConversationID;
    };

    EmbassyCouncil const Councils[] =
    {
        { 9171, 49929, 5861 }, // Stormwind Embassy: King Anduin Wrynn, High Exarch Turalyon, Alleria Windrunner
        { 9022, 49930, 5704 }, // Orgrimmar Embassy: Lady Sylvanas Windrunner and the Horde's envoys
    };
}

class player_allied_races_embassy : public PlayerScript
{
public:
    player_allied_races_embassy() : PlayerScript("player_allied_races_embassy") { }

    void OnUpdateArea(Player* player, uint32 newArea) override
    {
        if (player->GetSession()->PlayerLoading())
            return;

        for (EmbassyCouncil const& council : Councils)
        {
            if (council.AreaID != newArea)
                continue;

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
            return;
        }
    }

private:
    // map threads update their players at the same time
    std::mutex _lock;
    std::set<ObjectGuid::LowType> _heard;
};

void AddSC_allied_races_embassy()
{
    new player_allied_races_embassy();
}
