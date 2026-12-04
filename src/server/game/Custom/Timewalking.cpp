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

#include "Timewalking.h"
#include "Common.h"
#include "GameEventMgr.h"
#include "ObjectAccessor.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "LootMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "World.h"
#include <algorithm>
#include <iterator>

namespace
{
    // release order
    uint32 const Holidays[] = { HOLIDAY_TIMEWALKING_BC, HOLIDAY_TIMEWALKING_WOTLK, HOLIDAY_TIMEWALKING_CATACLYSM, HOLIDAY_TIMEWALKING_PANDARIA };

    // the visible marker of each rotation slot, and the level its dungeons open at
    uint32 const Markers[] = { 193101, 193102, 201001, 233495 };
    uint8 const MarkerMinLevel[] = { 71, 81, 86, 91 };

    struct RaidQueueInfo
    {
        uint32 LfgDungeonId;            // Blizzard's premade group entry
        uint32 HolidayId;
        uint32 Patch;                   // the Game.Patch tier that brought it
        uint32 OptionBroadcastTextId;   // Vormu's option
        uint32 GreetingTextId;          // Vormu's greeting (npc_text) during that week
        uint32 WeeklyQuestId;           // Disturbance Detected
    };

    RaidQueueInfo const RaidQueues[] =
    {
        { 1533, HOLIDAY_TIMEWALKING_BC,    PATCH_7_2_5, 132375, 32149,   47523 },   // Black Temple
        { 1677, HOLIDAY_TIMEWALKING_WOTLK, PATCH_7_3_5, 141713, 5421862, 50316 },   // Ulduar
    };

    RaidQueueInfo const* FindRaidQueue(uint32 lfgDungeonId)
    {
        for (RaidQueueInfo const& queue : RaidQueues)
            if (queue.LfgDungeonId == lfgDungeonId)
                return &queue;
        return nullptr;
    }

    bool IsRaidQueueOpenBySettings(RaidQueueInfo const& queue)
    {
        return Timewalking::AreRaidsOpen() && sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH) >= queue.Patch;
    }

    // the weekly reset of Legion's launch week (Tuesday 30 August 2016 with the default reset day)
    time_t Anchor()
    {
        tm t = { };
        t.tm_year = 2016 - 1900;
        t.tm_mon = 7;
        t.tm_mday = 28 + int(sWorld->getIntConfig(CONFIG_WEEKLY_RESET_DAY));    // the 28th was a Sunday
        t.tm_hour = int(sWorld->getIntConfig(CONFIG_WEEKLY_RESET_HOUR));
        t.tm_isdst = -1;
        return mktime(&t);
    }

    // counted in calendar days, so that a week past a daylight saving change still starts at the reset hour
    time_t AddDays(time_t time, int64 days)
    {
        tm t;
        localtime_r(&time, &t);
        t.tm_mday += int(days);
        t.tm_isdst = -1;
        return mktime(&t);
    }
}

uint32 Timewalking::GetIntervalWeeks()
{
    return std::max<uint32>(sWorld->getIntConfig(CONFIG_TIMEWALKING_INTERVAL), 1);
}

bool Timewalking::AreRaidsOpen()
{
    return sWorld->getBoolConfig(CONFIG_TIMEWALKING_ENABLE) && sWorld->getBoolConfig(CONFIG_TIMEWALKING_RAIDS)
        && sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH) >= PATCH_7_2_5;
}

bool Timewalking::IsRaidQueue(uint32 lfgDungeonId)
{
    return FindRaidQueue(lfgDungeonId) != nullptr;
}

bool Timewalking::IsQueueClosed(uint32 lfgDungeonId)
{
    RaidQueueInfo const* queue = FindRaidQueue(lfgDungeonId);
    return queue && !IsRaidQueueOpenBySettings(*queue);
}

bool Timewalking::IsRaidQueueActive(uint32 lfgDungeonId)
{
    RaidQueueInfo const* queue = FindRaidQueue(lfgDungeonId);
    return queue && IsRaidQueueOpenBySettings(*queue) && IsHolidayActive(HolidayIds(queue->HolidayId));
}

std::vector<Timewalking::RaidQueue> Timewalking::GetActiveRaidQueues()
{
    std::vector<RaidQueue> queues;
    for (RaidQueueInfo const& queue : RaidQueues)
        if (IsRaidQueueActive(queue.LfgDungeonId))
            queues.push_back({ queue.LfgDungeonId, queue.OptionBroadcastTextId });
    return queues;
}

uint32 Timewalking::GetVormuGreeting()
{
    for (RaidQueueInfo const& queue : RaidQueues)
        if (IsHolidayActive(HolidayIds(queue.HolidayId)))
            return queue.GreetingTextId;
    return RaidQueues[0].GreetingTextId;
}

bool Timewalking::IsQuestOpen(uint32 questId)
{
    for (RaidQueueInfo const& queue : RaidQueues)
        if (queue.WeeklyQuestId == questId)
            return IsRaidQueueOpenBySettings(queue);
    return true;
}

uint32 Timewalking::GetRaidLootId(uint32 creatureEntry, uint32 lootId)
{
    uint32 const raidLootId = RAID_LOOT_ENTRY_OFFSET + creatureEntry;
    return LootTemplates_Creature.HaveLootFor(raidLootId) ? raidLootId : lootId;
}

// The members of a council share one timewalking loot and one loot lockout: those of the member that carries it
uint32 Timewalking::GetLootCarrier(uint32 creatureEntry)
{
    switch (creatureEntry)
    {
        case 32927: // Runemaster Molgeim, Assembly of Iron
        case 32857: // Stormcaller Brundir, Assembly of Iron
            return 32867;   // Steelbreaker
        case 22950: // High Nethermancer Zerevor, Illidari Council
        case 22951: // Lady Malande, Illidari Council
        case 22952: // Veras Darkshadow, Illidari Council
            return 22949;   // Gathios the Shatterer
        case 23418: // Essence of Suffering, Reliquary of Souls
        case 23419: // Essence of Desire, Reliquary of Souls
            return 23420;   // Essence of Anger
        default:
            return creatureEntry;
    }
}

uint32 Timewalking::GetRaidChestLootId(uint32 gameObjectEntry)
{
    uint32 const raidLootId = RAID_LOOT_ENTRY_OFFSET + gameObjectEntry;
    return LootTemplates_Gameobject.HaveLootFor(raidLootId) ? raidLootId : 0;
}

namespace
{
    // Mists of Pandaria, the last slot, joined the rotation with 7.1.5
    uint32 GetOpenSlotCount()
    {
        uint32 const slots = uint32(std::size(Holidays));
        return sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH) >= PATCH_7_1_5 ? slots : slots - 1;
    }
}

int32 Timewalking::GetSlot(uint32 holidayId)
{
    for (uint32 slot = 0; slot < GetOpenSlotCount(); ++slot)
        if (Holidays[slot] == holidayId)
            return int32(slot);
    return -1;
}

time_t Timewalking::GetFirstStart(uint32 slot)
{
    return AddDays(Anchor(), int64(slot) * GetIntervalWeeks() * 7);
}

time_t Timewalking::GetCurrentStart(uint32 slot)
{
    time_t const now = time(nullptr);
    int64 const periodDays = int64(GetPeriodMinutes()) * MINUTE / DAY;
    time_t start = GetFirstStart(slot);
    if (now > start)
        start = AddDays(start, int64((now - start) / (periodDays * DAY)) * periodDays);
    if (now >= AddDays(start, 7))
        start = AddDays(start, periodDays);
    return start;
}

uint32 Timewalking::GetPeriodMinutes()
{
    return GetOpenSlotCount() * GetIntervalWeeks() * WEEK / MINUTE;
}

void Timewalking::PrepareCalendar()
{
    bool const enabled = sWorld->getBoolConfig(CONFIG_TIMEWALKING_ENABLE);
    time_t const period = time_t(GetPeriodMinutes()) * MINUTE;

    for (uint32 slot = 0; slot < std::size(Holidays); ++slot)
    {
        time_t const start = GetCurrentStart(slot);
        WorldDatabase.DirectPExecute("UPDATE custom_calendar_event SET StartDate = FROM_UNIXTIME(%u), EndDate = NULL, DurationDays = 7, "
            "RepeatDays = %u, Enabled = %u WHERE HolidayID = %u", uint32(start), uint32(period / DAY), uint32(enabled && slot < GetOpenSlotCount()), Holidays[slot]);
    }

    uint32 openRaids = 0;
    for (RaidQueueInfo const& queue : RaidQueues)
        if (IsRaidQueueOpenBySettings(queue))
            ++openRaids;

    TC_LOG_INFO("server.loading", ">> Timewalking: %s, one week every %u, %u raid(s) open", enabled ? "on" : "off", GetIntervalWeeks(), openRaids);
}

void Timewalking::UpdateMarker(Player* player)
{
    bool const enabled = sWorld->getBoolConfig(CONFIG_TIMEWALKING_ENABLE);
    for (uint32 slot = 0; slot < std::size(Holidays); ++slot)
    {
        bool const wanted = enabled && slot < GetOpenSlotCount() && player->getLevel() >= MarkerMinLevel[slot] && IsHolidayActive(HolidayIds(Holidays[slot]));
        if (wanted && !player->HasAura(Markers[slot]))
            player->CastSpell(player, Markers[slot], true);
        else if (!wanted && player->HasAura(Markers[slot]))
            player->RemoveAurasDueToSpell(Markers[slot]);
    }
}

void Timewalking::UpdateAllMarkers()
{
    ObjectAccessor::PostToAllPlayers([](Player* player) { UpdateMarker(player); });
}
