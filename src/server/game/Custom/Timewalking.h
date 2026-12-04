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

#ifndef TIMEWALKING_H
#define TIMEWALKING_H

#include "Define.h"
#include <ctime>
#include <vector>

class Player;

// Timewalking weeks come one expansion after the other in release order (The Burning Crusade, Wrath of
// the Lich King, Cataclysm, Mists of Pandaria), so the same one never comes twice in a row: one every
// Timewalking.Interval weeks, every three weeks by default, whatever the content tier.
namespace Timewalking
{
    uint32 GetIntervalWeeks();

    // The raids of retail 7.3.5, the Black Temple (from 7.2.5) and Ulduar (from 7.3.5), during their expansion's
    // week (Timewalking.Raids.Enable). They are only entered through Vormu, as at Blizzard: the leader of a premade
    // group of 10 to 30 signs it up for the week's raid.
    bool AreRaidsOpen();
    uint32 const PREMADE_RAID_MIN_PLAYERS = 10;
    bool IsRaidQueue(uint32 lfgDungeonId);
    // a raid queue the settings keep closed all week long
    bool IsQueueClosed(uint32 lfgDungeonId);
    // open now: its expansion's week runs and the settings open it
    bool IsRaidQueueActive(uint32 lfgDungeonId);
    // Vormu's gossip options of the week (BroadcastText) and her greeting (npc_text)
    struct RaidQueue
    {
        uint32 LfgDungeonId;
        uint32 OptionBroadcastTextId;
    };
    std::vector<RaidQueue> GetActiveRaidQueues();
    uint32 GetVormuGreeting();
    // a quest of a timewalking week may be offered: a raid's weekly quest waits for its raid
    bool IsQuestOpen(uint32 questId);

    // A timewalking raid boss has its own loot, the timewarped pieces without the tier tokens of its normal mode,
    // under its entry shifted by this offset; a boss chest the same, under its gameobject entry.
    uint32 const RAID_LOOT_ENTRY_OFFSET = 10000000;
    uint32 GetRaidLootId(uint32 creatureEntry, uint32 lootId);
    uint32 GetLootCarrier(uint32 creatureEntry);
    // 0 when the chest has none
    uint32 GetRaidChestLootId(uint32 gameObjectEntry);

    // rotation slot of a timewalking holiday, -1 for any other holiday
    int32 GetSlot(uint32 holidayId);
    // a week of that slot, starting at the weekly reset
    time_t GetFirstStart(uint32 slot);
    // the running week of that slot, or its next one
    time_t GetCurrentStart(uint32 slot);
    // minutes between two weeks of the same slot
    uint32 GetPeriodMinutes();

    // writes the coming weeks of each expansion into custom_calendar_event; to run before
    // CalendarAnnouncements::Publish
    void PrepareCalendar();

    // the buff that tells which expansion's week is running, given to whoever is old enough for its dungeons
    void UpdateMarker(Player* player);
    // the same for everyone online, when a week starts or ends
    void UpdateAllMarkers();
}

#endif
