////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
///      Based on TrinityCore code       ///
///   Copyright 2008-2012 TrinityCore    ///
///   <http://www.trinitycore.org/>      ///
///   Copyright 2005-2009 MaNGOS         ///
///   <http://getmangos.com/>            ///
///                                      ///
////////////////////////////////////////////

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Player.h"
#include "Timewalking.h"

// Vormu, Timewalking Master: during an expansion's timewalking week, the leader of a premade group of 10 to 30 signs
// it up with her for the week's raid, as at Blizzard; the queue itself checks the group's size.
class npc_vormu : public CreatureScript
{
public:
    npc_vormu() : CreatureScript("npc_vormu") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        // a member of a group lets its leader speak for it
        Group* group = player->GetGroup();
        if (!group || group->IsLeader(player->GetGUID()))
            for (Timewalking::RaidQueue const& queue : Timewalking::GetActiveRaidQueues())
                player->ADD_GOSSIP_ITEM_BT(GossipOptionNpc::None, queue.OptionBroadcastTextId, GOSSIP_SENDER_MAIN, queue.LfgDungeonId);

        player->SEND_GOSSIP_MENU(Timewalking::GetVormuGreeting(), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        // the week may have ended with the menu open
        if (!Timewalking::IsRaidQueueActive(action))
            return true;

        lfg::LfgDungeonSet dungeons;
        dungeons.insert(action);
        sLFGMgr->JoinLfg(player, player->GetSpecializationRoleMaskForGroup(), dungeons);
        return true;
    }
};

void AddSC_timewalking()
{
    new npc_vormu();
}
