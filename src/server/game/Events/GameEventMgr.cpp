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

#include "GameEventMgr.h"
#include "CalendarAnnouncements.h"
#include "Timewalking.h"
#include "BattlegroundMgr.h"
#include "DatabaseEnv.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "Language.h"
#include "Log.h"
#include "MapManager.h"
#include "ObjectMgr.h"
#include "OutdoorPvPMgr.h"
#include "Player.h"
#include "PoolMgr.h"
#include "QuestData.h"
#include "UnitAI.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldStateMgr.h"
#include <WowTime.hpp>

static uint32 timerConstant = 946684800; // 01/01/2000 00:00:00

// yearly events keep the calendar day and hour of their start: a fixed step of 365 days slips a day every leap year
static uint32 const YearlyOccurence = 365 * DAY / MINUTE;
static std::set<uint16> YearlyEvents;
// events that follow the dates of their holiday only (the Darkmoon Faire, rewritten at each startup)
static std::set<uint16> DatedEvents;

static time_t GetYearlyDate(tm const& origin, int year)
{
    tm date = origin;
    date.tm_year = year;
    date.tm_isdst = -1;
    return mktime(&date);
}

// the start moves to the latest anniversary already reached, the period runs to the next one
static void AnchorYearlyEvent(GameEventData& data, time_t now)
{
    if (data.start > now)
        return;

    tm origin, today;
    localtime_r(&data.start, &origin);
    localtime_r(&now, &today);

    int year = today.tm_year;
    time_t start = GetYearlyDate(origin, year);
    if (start > now)
        start = GetYearlyDate(origin, --year);

    data.start = start;
    data.occurence = uint32((GetYearlyDate(origin, year + 1) - start) / MINUTE);
}

// A holiday whose date moves each year (Pilgrim's Bounty follows Thanksgiving) lists its dates in Holidays.db2:
// while that list reaches the current year, the event starts on the listed date the calendar shows
static bool AnchorHolidayDates(GameEventData& data, time_t now)
{
    HolidaysEntry const* holiday = sHolidaysStore.LookupEntry(data.holiday_id);
    if (!holiday || holiday->Looping)
        return false;

    // year 31 alone means every year (Midsummer, Brewfest...): those keep their yearly anchoring;
    // inside a list of years it is 2031
    bool everyYear = true;
    for (int32 packed : holiday->Date)
        if (packed && ((packed >> 24) & 0x1F) != 0x1F)
            everyYear = false;
    if (everyYear)
        return false;

    std::vector<time_t> dates;
    for (int32 packed : holiday->Date)
    {
        if (!packed)
            continue;

        tm date = {};
        date.tm_min = packed & 0x3F;
        date.tm_hour = (packed >> 6) & 0x1F;
        date.tm_mday = ((packed >> 14) & 0x3F) + 1;
        date.tm_mon = (packed >> 20) & 0xF;
        date.tm_year = ((packed >> 24) & 0x1F) + 100;
        date.tm_isdst = -1;
        dates.push_back(mktime(&date));
    }

    // a hidden first phase (the Darkmoon Faire's two days of setup) comes before the event itself
    if (!holiday->CalendarFlags[0] && holiday->Duration[1])
        for (time_t& date : dates)
            date += time_t(holiday->Duration[0]) * HOUR;

    std::sort(dates.begin(), dates.end());
    if (dates.empty() || dates.back() + time_t(YearlyOccurence) * MINUTE <= now)
        return false;

    auto next = std::upper_bound(dates.begin(), dates.end(), now);
    time_t const start = next == dates.begin() ? *next : *std::prev(next);
    auto following = std::upper_bound(dates.begin(), dates.end(), start);
    data.start = start;
    data.occurence = following != dates.end() ? uint32((*following - start) / MINUTE) : YearlyOccurence;
    return true;
}

GameEventMgr::ActiveEvents const& GameEventMgr::GetActiveEventList() const
{
    return m_ActiveEvents;
}

GameEventMgr::GameEventDataMap const& GameEventMgr::GetEventMap() const
{
    return mGameEvent;
}

// Events that belong to a content tier: they stay off while the server runs an earlier one
static uint32 GetEventRequiredPatch(uint16 entry)
{
    if (entry >= 117 && entry <= 125)   // the Sentinax over the Broken Shore
        return PATCH_7_2;
    return 0;
}

bool GameEventMgr::CheckOneGameEvent(uint16 entry) const
{
    if (sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH) < GetEventRequiredPatch(entry))
        return false;

    // Mists of Pandaria timewalking came with 7.1.5
    if (mGameEvent[entry].holiday_id == HOLIDAY_TIMEWALKING_PANDARIA && sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH) < PATCH_7_1_5)
        return false;

    // timewalking switched off: its weeks never start, so its queues, quests and vendors stay away
    if (!sWorld->getBoolConfig(CONFIG_TIMEWALKING_ENABLE))
        switch (mGameEvent[entry].holiday_id)
        {
            case HOLIDAY_TIMEWALKING_BC:
            case HOLIDAY_TIMEWALKING_WOTLK:
            case HOLIDAY_TIMEWALKING_CATACLYSM:
            case HOLIDAY_TIMEWALKING_PANDARIA:
                return false;
            default:
                break;
        }

    switch (mGameEvent[entry].state)
    {
    default:
    case GAMEEVENT_NORMAL:
    {
        time_t currenttime = GameTime::GetGameTime();
        // Get the event information
        return mGameEvent[entry].start < currenttime
            && currenttime < mGameEvent[entry].end
            && (currenttime - mGameEvent[entry].start) % (mGameEvent[entry].occurence * MINUTE) < mGameEvent[entry].length * MINUTE;
    }
    // if the state is conditions or nextphase, then the event should be active
    case GAMEEVENT_WORLD_CONDITIONS:
    case GAMEEVENT_WORLD_NEXTPHASE:
        return true;
        // finished world events are inactive
    case GAMEEVENT_WORLD_FINISHED:
    case GAMEEVENT_INTERNAL:
        return false;
        // if inactive world event, check the prerequisite events
    case GAMEEVENT_WORLD_INACTIVE:
    {
        time_t currenttime = GameTime::GetGameTime();
        for (auto itr = mGameEvent[entry].prerequisite_events.begin(); itr != mGameEvent[entry].prerequisite_events.end(); ++itr)
        {
            if ((mGameEvent[*itr].state != GAMEEVENT_WORLD_NEXTPHASE && mGameEvent[*itr].state != GAMEEVENT_WORLD_FINISHED) ||   // if prereq not in nextphase or finished state, then can't start this one
                mGameEvent[*itr].nextstart > currenttime)               // if not in nextphase state for long enough, can't start this one
                return false;
        }
        // all prerequisite events are met
        // but if there are no prerequisites, this can be only activated through gm command
        return !(mGameEvent[entry].prerequisite_events.empty());
    }
    }
}

uint32 GameEventMgr::NextCheck(uint16 entry) const
{
    time_t currenttime = GameTime::GetGameTime();

    // for NEXTPHASE state world events, return the delay to start the next event, so the followup event will be checked correctly
    if ((mGameEvent[entry].state == GAMEEVENT_WORLD_NEXTPHASE || mGameEvent[entry].state == GAMEEVENT_WORLD_FINISHED) && mGameEvent[entry].nextstart >= currenttime)
        return uint32(mGameEvent[entry].nextstart - currenttime);

    // for CONDITIONS state world events, return the length of the wait period, so if the conditions are met, this check will be called again to set the timer as NEXTPHASE event
    if (mGameEvent[entry].state == GAMEEVENT_WORLD_CONDITIONS)
    {
        if (mGameEvent[entry].length)
            return mGameEvent[entry].length * 60;
        return max_ge_check_delay;
    }

    // outdated event: we return max
    if (currenttime > mGameEvent[entry].end)
        return max_ge_check_delay;

    // never started event, we return delay before start
    if (mGameEvent[entry].start > currenttime)
        return uint32(mGameEvent[entry].start - currenttime);

    uint32 delay;
    // in event, we return the end of it
    if ((((currenttime - mGameEvent[entry].start) % (mGameEvent[entry].occurence * 60)) < (mGameEvent[entry].length * 60)))
        // we return the delay before it ends
        delay = (mGameEvent[entry].length * MINUTE) - ((currenttime - mGameEvent[entry].start) % (mGameEvent[entry].occurence * MINUTE));
    else                                                    // not in window, we return the delay before next start
        delay = (mGameEvent[entry].occurence * MINUTE) - ((currenttime - mGameEvent[entry].start) % (mGameEvent[entry].occurence * MINUTE));
    // In case the end is before next check
    if (mGameEvent[entry].end < time_t(currenttime + delay))
        return uint32(mGameEvent[entry].end - currenttime);
    return delay;
}

void GameEventMgr::StartInternalEvent(uint16 event_id)
{
    if (event_id < 1 || event_id >= mGameEvent.size())
        return;

    if (!mGameEvent[event_id].isValid())
        return;

    if (m_ActiveEvents.find(event_id) != m_ActiveEvents.end())
        return;

    StartEvent(event_id);
}

bool GameEventMgr::StartEvent(uint16 event_id, bool overwrite)
{
    GameEventData &data = mGameEvent[event_id];
    if (data.state == GAMEEVENT_NORMAL || data.state == GAMEEVENT_INTERNAL)
    {
        AddActiveEvent(event_id);
        ApplyNewEvent(event_id);
        if (overwrite)
        {
            mGameEvent[event_id].start = GameTime::GetGameTime();
            if (data.end <= data.start)
                data.end = data.start + data.length;
        }

        sOutdoorPvPMgr->HandleGameEventStart(event_id);
        return false;
    }
    if (data.state == GAMEEVENT_WORLD_INACTIVE)
        // set to conditions phase
        data.state = GAMEEVENT_WORLD_CONDITIONS;

    // add to active events
    AddActiveEvent(event_id);
    // add spawns
    ApplyNewEvent(event_id);

    // check if can go to next state
    bool conditions_met = CheckOneGameEventConditions(event_id);
    // save to db
    SaveWorldEventStateToDB(event_id);
    // force game event update to set the update timer if conditions were met from a command
    // this update is needed to possibly start events dependent on the started one
    // or to scedule another update where the next event will be started
    if (overwrite && conditions_met)
        sWorld->ForceGameEventUpdate();

    sOutdoorPvPMgr->HandleGameEventStart(event_id);

    return conditions_met;
}

void GameEventMgr::StopEvent(uint16 event_id, bool overwrite)
{
    GameEventData &data = mGameEvent[event_id];
    bool serverwide_evt = data.state != GAMEEVENT_NORMAL && data.state != GAMEEVENT_INTERNAL;

    RemoveActiveEvent(event_id);
    UnApplyEvent(event_id);

    if (overwrite && !serverwide_evt)
    {
        data.start = GameTime::GetGameTime() - data.length * MINUTE;
        if (data.end <= data.start)
            data.end = data.start + data.length;
    }
    else if (serverwide_evt)
    {
        // if finished world event, then only gm command can stop it
        if (overwrite || data.state != GAMEEVENT_WORLD_FINISHED)
        {
            // reset conditions
            data.nextstart = 0;
            data.state = GAMEEVENT_WORLD_INACTIVE;
            for (auto& condition : data.conditions)
                condition.second.done = 0;

            CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
            CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_ALL_GAME_EVENT_CONDITION_SAVE);
            stmt->setUInt16(0, event_id);
            trans->Append(stmt);

            stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GAME_EVENT_SAVE);
            stmt->setUInt16(0, event_id);
            trans->Append(stmt);

            CharacterDatabase.CommitTransaction(trans);
        }
    }

    if (event_id == 308) //Un'goro Madness (Micro-Holiday)
    {
        time_t t = GameTime::GetGameTime();
        struct tm * now = localtime(&t);
        uint16 new_year = (now->tm_year + 1900) + 1;

        WorldDatabase.PExecute("UPDATE game_event SET end_time='%u-03-19 23:59:00' WHERE eventEntry IN (309,310,311,312);", new_year);
        WorldDatabase.PExecute("UPDATE game_event SET start_time='%u-03-17 00:00:00' WHERE eventEntry = 308;", new_year);
    }
}

void GameEventMgr::LoadFromDB()
{
    {
        uint32 oldMSTime = getMSTime();
        //       1           2                           3                         4          5       6        7            8
        QueryResult result = WorldDatabase.Query("SELECT eventEntry, UNIX_TIMESTAMP(start_time), UNIX_TIMESTAMP(end_time), occurence, length, holiday, description, world_event FROM game_event");
        if (!result)
        {
            mGameEvent.clear();
            TC_LOG_ERROR("server.loading", ">> Loaded 0 game events. DB table `game_event` is empty.");

            return;
        }

        YearlyEvents.clear();
        DatedEvents.clear();

        uint32 count = 0;
        do
        {
            Field* fields = result->Fetch();

            uint16 event_id = fields[0].GetUInt16();
            if (event_id == 0)
            {
                TC_LOG_ERROR("sql.sql", "`game_event` game event entry 0 is reserved and can't be used.");
                continue;
            }

            GameEventData& pGameEvent = mGameEvent[event_id];
            uint64 starttime = fields[1].GetUInt64();
            pGameEvent.start = time_t(starttime);
            uint64 endtime = fields[2].GetUInt64();
            if (fields[2].IsNull())
                endtime = GameTime::GetGameTime() + 63072000; // add 2 years to current date
            pGameEvent.end = time_t(endtime);
            pGameEvent.occurence = fields[3].GetUInt64();
            pGameEvent.length = fields[4].GetUInt64();
            pGameEvent.holiday_id = HolidayIds(fields[5].GetUInt32());

            pGameEvent.state = static_cast<GameEventState>(fields[7].GetUInt8());
            pGameEvent.nextstart = 0;

            if (pGameEvent.length == 0 && pGameEvent.state == GAMEEVENT_NORMAL)                            // length>0 is validity check
            {
                TC_LOG_ERROR("sql.sql", "`game_event` game event id (%i) isn't a world event and has length = 0, thus it can't be used.", event_id);
                continue;
            }

            if (pGameEvent.holiday_id != HOLIDAY_NONE)
            {
                if (!sHolidaysStore.LookupEntry(pGameEvent.holiday_id))
                {
                    TC_LOG_ERROR("sql.sql", "`game_event` game event id (%i) have not existed holiday id %u.", event_id, pGameEvent.holiday_id);
                    pGameEvent.holiday_id = HOLIDAY_NONE;
                }
            }

            pGameEvent.description = fields[6].GetString();

            // timewalking weeks follow the realm's rotation, not the dates of the table; counted from the
            // running or coming week, so that a daylight saving change does not shift them by an hour
            int32 const timewalkingSlot = Timewalking::GetSlot(pGameEvent.holiday_id);
            if (timewalkingSlot >= 0)
            {
                pGameEvent.start = Timewalking::GetCurrentStart(uint32(timewalkingSlot));
                pGameEvent.occurence = Timewalking::GetPeriodMinutes();
                pGameEvent.length = WEEK / MINUTE;
            }

            // the Great Gnomeregan Run follows its calendar date (Custom.GnomereganRun.*), not a period in minutes
            if (pGameEvent.holiday_id == GreatGnomereganRun::HOLIDAY_ID)
            {
                pGameEvent.start = GreatGnomereganRun::GetCurrentStart();
                pGameEvent.occurence = uint32((GreatGnomereganRun::GetNextStart(pGameEvent.start) - pGameEvent.start) / MINUTE);
                pGameEvent.length = sWorld->getIntConfig(CONFIG_GNOMEREGAN_RUN_DAYS) * DAY / MINUTE;
            }

            if (pGameEvent.holiday_id == DarkmoonFaire::HOLIDAY_ID && AnchorHolidayDates(pGameEvent, GameTime::GetGameTime()))
                DatedEvents.insert(event_id);
            else if (pGameEvent.occurence == YearlyOccurence && timewalkingSlot < 0 && pGameEvent.holiday_id != GreatGnomereganRun::HOLIDAY_ID)
            {
                YearlyEvents.insert(event_id);
                if (!AnchorHolidayDates(pGameEvent, GameTime::GetGameTime()))
                    AnchorYearlyEvent(pGameEvent, GameTime::GetGameTime());
            }

            ++count;
        } while (result->NextRow());

        TC_LOG_INFO("server.loading", ">> Loaded %u game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));

    }

    TC_LOG_INFO("server.loading", "Loading Game Event Saves Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                       0       1        2
        QueryResult result = CharacterDatabase.Query("SELECT eventEntry, state, next_start FROM game_event_save");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 game event saves in game events. DB table `game_event_save` is empty.");

        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_save` game event entry (%i) is out of range compared to max event entry in `game_event`", event_id);
                    continue;
                }

                if (mGameEvent[event_id].state != GAMEEVENT_NORMAL && mGameEvent[event_id].state != GAMEEVENT_INTERNAL)
                {
                    mGameEvent[event_id].state = static_cast<GameEventState>(fields[1].GetUInt8());
                    mGameEvent[event_id].nextstart = time_t(fields[2].GetUInt32());
                }
                else
                {
                    TC_LOG_ERROR("sql.sql", "game_event_save includes event save for non-worldevent id %u", event_id);
                    continue;
                }

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u game event saves in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));

        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Prerequisite Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                   0             1
        QueryResult result = WorldDatabase.Query("SELECT eventEntry, prerequisite_event FROM game_event_prerequisite");
        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 game event prerequisites in game events. DB table `game_event_prerequisite` is empty.");

        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_prerequisite` game event id (%i) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                if (mGameEvent[event_id].state != GAMEEVENT_NORMAL && mGameEvent[event_id].state != GAMEEVENT_INTERNAL)
                {
                    uint16 prerequisite_event = fields[1].GetUInt32();
                    if (prerequisite_event >= mGameEvent.size())
                    {
                        TC_LOG_ERROR("sql.sql", "`game_event_prerequisite` game event prerequisite id (%i) is out of range compared to max event id in `game_event`", prerequisite_event);
                        continue;
                    }
                    mGameEvent[event_id].prerequisite_events.insert(prerequisite_event);
                }
                else
                {
                    TC_LOG_ERROR("sql.sql", "game_event_prerequisiste includes event entry for non-worldevent id %u", event_id);
                    continue;
                }

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u game event prerequisites in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));

        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Creature Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                       1                2
        QueryResult result = WorldDatabase.Query("SELECT creature.guid, game_event_creature.eventEntry FROM creature"
            " JOIN game_event_creature ON creature.guid = game_event_creature.guid");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 creatures in game events. DB table `game_event_creature` is empty");

        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                ObjectGuid::LowType guid = fields[0].GetUInt64();
                int16 event_id = fields[1].GetInt16();

                int32 internal_event_id = mGameEvent.size() + event_id - 1;

                if (internal_event_id < 0 || internal_event_id >= int32(mGameEventCreatureGuids.size()))
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_creature` game event id (%i) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                GuidList& crelist = mGameEventCreatureGuids[internal_event_id];
                crelist.push_back(guid);

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u creatures in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));

        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event GO Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                      0                1
        QueryResult result = WorldDatabase.Query("SELECT gameobject.guid, game_event_gameobject.eventEntry FROM gameobject"
            " JOIN game_event_gameobject ON gameobject.guid=game_event_gameobject.guid");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 gameobjects in game events. DB table `game_event_gameobject` is empty.");

        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                ObjectGuid::LowType guid = fields[0].GetUInt64();
                int16 event_id = fields[1].GetInt16();

                int32 internal_event_id = mGameEvent.size() + event_id - 1;

                if (internal_event_id < 0 || internal_event_id >= int32(mGameEventGameobjectGuids.size()))
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_gameobject` game event id (%i) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                GuidList& golist = mGameEventGameobjectGuids[internal_event_id];
                golist.push_back(guid);

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u gameobjects in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Model/Equipment Change Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                       0                     1                              2                               3
        QueryResult result = WorldDatabase.Query("SELECT creature.guid, creature.id, game_event_model_equip.eventEntry, game_event_model_equip.modelid, game_event_model_equip.equipment_id "
            "FROM creature JOIN game_event_model_equip ON creature.guid=game_event_model_equip.guid");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 model/equipment changes in game events. DB table `game_event_model_equip` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                ObjectGuid::LowType guid = fields[0].GetUInt64();
                uint32 entry = fields[1].GetUInt32();
                uint16 event_id = fields[2].GetUInt16();

                if (event_id >= mGameEventModelEquip.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_model_equip` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                ModelEquipList& equiplist = mGameEventModelEquip[event_id];
                ModelEquip newModelEquipSet;
                newModelEquipSet.modelid = fields[3].GetUInt32();
                newModelEquipSet.equipment_id = fields[4].GetUInt8();
                newModelEquipSet.equipement_id_prev = 0;
                newModelEquipSet.modelid_prev = 0;

                if (newModelEquipSet.equipment_id > 0)
                {
                    int8 equipId = static_cast<int8>(newModelEquipSet.equipment_id);
                    if (!sObjectMgr->GetEquipmentInfo(entry, equipId))
                    {
                        TC_LOG_ERROR("sql.sql", "Table `game_event_model_equip` have creature (Guid: " UI64FMTD ") with equipment_id %u not found in table `creature_equip_template`, set to no equipment.",
                            guid, newModelEquipSet.equipment_id);
                        continue;
                    }
                }

                equiplist.push_back(std::make_pair(guid, newModelEquipSet));

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u model/equipment changes in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Quest Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                               0     1      2
        QueryResult result = WorldDatabase.Query("SELECT id, quest, eventEntry FROM game_event_creature_quest");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 quests additions in game events. DB table `game_event_creature_quest` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint32 id = fields[0].GetUInt32();
                uint32 quest = fields[1].GetUInt32();
                uint16 event_id = fields[2].GetUInt16();

                if (event_id >= mGameEventCreatureQuests.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_creature_quest` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                // a timewalking raid's weekly quest waits for its raid (Timewalking.Raids.Enable, Game.Patch)
                if (!Timewalking::IsQuestOpen(quest))
                    continue;

                QuestRelList& questlist = mGameEventCreatureQuests[event_id];
                questlist.push_back(QuestRelation(id, quest));

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u quests additions in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event GO Quest Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                               0     1      2
        QueryResult result = WorldDatabase.Query("SELECT id, quest, eventEntry FROM game_event_gameobject_quest");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 go quests additions in game events. DB table `game_event_gameobject_quest` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint32 id = fields[0].GetUInt32();
                uint32 quest = fields[1].GetUInt32();
                uint16 event_id = fields[2].GetUInt16();

                if (event_id >= mGameEventGameObjectQuests.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_gameobject_quest` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                QuestRelList& questlist = mGameEventGameObjectQuests[event_id];
                questlist.push_back(QuestRelation(id, quest));

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u quests additions in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Quest Condition Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                 0       1         2             3
        QueryResult result = WorldDatabase.Query("SELECT quest, eventEntry, condition_id, num FROM game_event_quest_condition");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 quest event conditions in game events. DB table `game_event_quest_condition` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint32 quest = fields[0].GetUInt32();
                uint16 event_id = fields[1].GetUInt16();
                uint32 condition = fields[2].GetUInt32();
                float num = fields[3].GetFloat();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_quest_condition` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                mQuestToEventConditions[quest].event_id = event_id;
                mQuestToEventConditions[quest].condition = condition;
                mQuestToEventConditions[quest].num = num;

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u quest event conditions in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Condition Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                  0          1            2             3                      4
        QueryResult result = WorldDatabase.Query("SELECT eventEntry, condition_id, req_num, max_world_state_field, done_world_state_field FROM game_event_condition");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 conditions in game events. DB table `game_event_condition` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();
                uint32 condition = fields[1].GetUInt32();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_condition` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                mGameEvent[event_id].conditions[condition].reqNum = fields[2].GetFloat();
                mGameEvent[event_id].conditions[condition].done = 0;
                mGameEvent[event_id].conditions[condition].max_world_state = fields[3].GetUInt16();
                mGameEvent[event_id].conditions[condition].done_world_state = fields[4].GetUInt16();

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u conditions in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Condition Save Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                      0           1         2
        QueryResult result = CharacterDatabase.Query("SELECT eventEntry, condition_id, done FROM game_event_condition_save");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 condition saves in game events. DB table `game_event_condition_save` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();
                uint32 condition = fields[1].GetUInt32();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_condition_save` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                auto itr = mGameEvent[event_id].conditions.find(condition);
                if (itr != mGameEvent[event_id].conditions.end())
                {
                    itr->second.done = fields[2].GetFloat();
                }
                else
                {
                    TC_LOG_ERROR("sql.sql", "game_event_condition_save contains not present condition evt id %u cond id %u", event_id, condition);
                    continue;
                }

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u condition saves in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event NPCflag Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                0       1        2
        QueryResult result = WorldDatabase.Query("SELECT guid, eventEntry, npcflag FROM game_event_npcflag");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 npcflags in game events. DB table `game_event_npcflag` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                ObjectGuid::LowType guid = fields[0].GetUInt64();
                uint16 event_id = fields[1].GetUInt16();
                uint32 npcflag = fields[2].GetUInt32();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_npcflag` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                mGameEventNPCFlags[event_id].emplace_back(guid, npcflag);

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u npcflags in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Seasonal Quest Relations...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                  0          1
        QueryResult result = WorldDatabase.Query("SELECT questId, eventEntry FROM game_event_seasonal_questrelation");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 seasonal quests additions in game events. DB table `game_event_seasonal_questrelation` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint32 questId = fields[0].GetUInt32();
                uint16 eventEntry = fields[1].GetUInt16();

                if (!sQuestDataStore->GetQuestTemplate(questId))
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_seasonal_questrelation` quest id (%u) does not exist in `quest_template`", questId);
                    continue;
                }

                if (eventEntry >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_seasonal_questrelation` event id (%u) is out of range compared to max event in `game_event`", eventEntry);
                    continue;
                }

                _questToEventLinks[questId] = eventEntry;
                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u quests additions in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Vendor Additions Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                    0        1    2       3         4          5          6
        QueryResult result = WorldDatabase.Query("SELECT eventEntry, guid, item, maxcount, incrtime, ExtendedCost, type FROM game_event_npc_vendor ORDER BY guid, slot ASC");

        if (!result)
            TC_LOG_INFO("server.loading", ">> Loaded 0 vendor additions in game events. DB table `game_event_npc_vendor` is empty.");
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();

                if (event_id >= mGameEventVendors.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_npc_vendor` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                NPCVendorList& vendors = mGameEventVendors[event_id];
                NPCVendorEntry newEntry;
                ObjectGuid::LowType guid = fields[1].GetUInt32();
                newEntry.item = fields[2].GetUInt32();
                newEntry.maxcount = fields[3].GetUInt32();
                newEntry.incrtime = fields[4].GetUInt32();
                newEntry.ExtendedCost = fields[5].GetUInt32();
                newEntry.Type = fields[6].GetUInt8();
                // get the event npc flag for checking if the npc will be vendor during the event or not
                uint32 event_npc_flag = 0;
                NPCFlagList& flist = mGameEventNPCFlags[event_id];
                for (NPCFlagList::const_iterator itr = flist.begin(); itr != flist.end(); ++itr)
                {
                    if (itr->first == guid)
                    {
                        event_npc_flag = itr->second;
                        break;
                    }
                }
                // get creature entry
                newEntry.entry = 0;

                if (CreatureData const* data = sObjectMgr->GetCreatureData(guid))
                    newEntry.entry = data->id;

                // check validity with event's npcflag
                if (!sObjectMgr->IsVendorItemValid(newEntry.entry, newEntry.item, newEntry.maxcount, newEntry.incrtime, newEntry.ExtendedCost, newEntry.Type, nullptr, nullptr, event_npc_flag))
                    continue;

                vendors.push_back(newEntry);

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u vendor additions in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event Pool Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                               0                         1
        QueryResult result = WorldDatabase.Query("SELECT pool_template.entry, game_event_pool.eventEntry FROM pool_template"
            " JOIN game_event_pool ON pool_template.entry = game_event_pool.pool_entry");

        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> Loaded 0 pools for game events. DB table `game_event_pool` is empty.");
        }
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint32 entry = fields[0].GetUInt32();
                int16 event_id = fields[1].GetInt16();

                int32 internal_event_id = mGameEvent.size() + event_id - 1;

                if (internal_event_id < 0 || internal_event_id >= int32(mGameEventPoolIds.size()))
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_pool` game event id (%i) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                if (!sPoolMgr->CheckPool(entry))
                {
                    TC_LOG_ERROR("sql.sql", "Pool Id (%u) has all creatures or gameobjects with explicit chance sum <>100 and no equal chance defined. The pool system cannot pick one to spawn.", entry);
                    continue;
                }

                IdList& poollist = mGameEventPoolIds[internal_event_id];
                poollist.push_back(entry);

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u pools for game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }

    TC_LOG_INFO("server.loading", "Loading Game Event WorldState Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                    0              1           2         3        4
        QueryResult result = WorldDatabase.Query("SELECT `eventEntry`, `WorldStateID`, `Type`, `TypeID`, `Value`  FROM game_event_worldstate");

        if (!result)
            TC_LOG_INFO("server.loading", ">> Loaded 0 npcflags in game events. DB table `game_event_worldstate` is empty.");
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_worldstate` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }
                GameEventWorldState gews;
                gews.WorldStateID = fields[1].GetUInt16();
                gews.Type = fields[2].GetUInt8();
                gews.TypeID = fields[3].GetUInt16();
                gews.Value = fields[4].GetUInt32();

                mGameEventWorldState[event_id].push_back(gews);

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u WorldState in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
        for (auto& iter : mGameEventWorldState)
            for (auto& itr : iter)
                sWorldStateMgr.SetWorldState(itr.WorldStateID, 0, 0);
    }

    TC_LOG_INFO("server.loading", "Loading Game Event WorldQuest Data...");
    {
        uint32 oldMSTime = getMSTime();

        //                                                    0           1           2
        QueryResult result = WorldDatabase.Query("SELECT `eventEntry`, `quest`, `VariableID`  FROM game_event_worldquest");

        if (!result)
            TC_LOG_INFO("server.loading", ">> Loaded 0 npcflags in game events. DB table `game_event_worldquest` is empty.");
        else
        {
            uint32 count = 0;
            do
            {
                Field* fields = result->Fetch();

                uint16 event_id = fields[0].GetUInt16();

                if (event_id >= mGameEvent.size())
                {
                    TC_LOG_ERROR("sql.sql", "`game_event_worldquest` game event id (%u) is out of range compared to max event id in `game_event`", event_id);
                    continue;
                }

                mGameEventWorldQuest[event_id].emplace_back(fields[1].GetUInt32(), fields[2].GetUInt32());

                ++count;
            } while (result->NextRow());

            TC_LOG_INFO("server.loading", ">> Loaded %u WorldQuest in game events in %u ms", count, GetMSTimeDiffToNow(oldMSTime));
        }
    }
}

uint32 GameEventMgr::GetNPCFlag(Creature* cr)
{
    uint32 mask = 0;
    ObjectGuid::LowType guid = cr->GetDBTableGUIDLow();

    for (auto activeEvent : m_ActiveEvents)
    {
        for (auto& itr : mGameEventNPCFlags[activeEvent])
            if (itr.first == guid)
                mask |= itr.second;
    }

    return mask;
}

void GameEventMgr::Initialize()
{
    QueryResult result = WorldDatabase.Query("SELECT MAX(eventEntry) FROM game_event");
    if (result)
    {
        Field* fields = result->Fetch();

        uint32 maxEventId = fields[0].GetUInt16();

        // Id starts with 1 and vector with 0, thus increment
        maxEventId++;

        mGameEvent.resize(maxEventId);
        mGameEventCreatureGuids.resize(maxEventId * 2 - 1);
        mGameEventGameobjectGuids.resize(maxEventId * 2 - 1);
        mGameEventCreatureQuests.resize(maxEventId);
        mGameEventGameObjectQuests.resize(maxEventId);
        mGameEventVendors.resize(maxEventId);
        mGameEventPoolIds.resize(maxEventId * 2 - 1);
        mGameEventNPCFlags.resize(maxEventId);
        mGameEventModelEquip.resize(maxEventId);
        mGameEventWorldState.resize(maxEventId);
        mGameEventWorldQuest.resize(maxEventId);
    }
}

uint32 GameEventMgr::StartSystem()                           // return the next event delay in ms
{
    m_ActiveEvents.clear();
    uint32 delay = Update();
    isSystemInit = true;

    return delay;
}

void GameEventMgr::StartArenaSeason()
{
    // read from the configuration the world state is built from: the world state was not found this early, and its
    // "missing" value cut to 8 bits read as season 255
    uint32 season = sWorld->getIntConfig(CONFIG_ARENA_SEASON_ID);
    if (!season)
        return;
    QueryResult result = WorldDatabase.PQuery("SELECT eventEntry FROM game_event_arena_seasons WHERE season = '%i'", season);

    if (!result)
    {
        TC_LOG_ERROR("gameevent", "ArenaSeason (%u) must be an existant Arena Season", season);
        return;
    }

    Field* fields = result->Fetch();
    uint16 eventId = fields[0].GetUInt16();

    if (eventId >= mGameEvent.size())
    {
        TC_LOG_ERROR("gameevent", "EventEntry %u for ArenaSeason (%u) does not exists", eventId, season);
        return;
    }

    StartEvent(eventId, true);
    TC_LOG_INFO("gameevent", "Arena Season %u started...", season);

}

uint32 GameEventMgr::Update()                               // return the next event delay in ms
{
    time_t currenttime = GameTime::GetGameTime();
    uint32 nextEventDelay = max_ge_check_delay;             // 1 day
    std::set<uint16> activate, deactivate;
    for (size_t itr = 1; itr < mGameEvent.size(); ++itr)
    {
        if (DatedEvents.count(uint16(itr)) && currenttime >= mGameEvent[itr].start + time_t(mGameEvent[itr].occurence) * MINUTE)
            AnchorHolidayDates(mGameEvent[itr], currenttime);

        // a yearly event that came round moves on to its next calendar date
        if (YearlyEvents.count(uint16(itr)) && currenttime >= mGameEvent[itr].start + time_t(mGameEvent[itr].occurence) * MINUTE)
            if (!AnchorHolidayDates(mGameEvent[itr], currenttime))
                AnchorYearlyEvent(mGameEvent[itr], currenttime);

        // must do the activating first, and after that the deactivating
        // so first queue it
        //TC_LOG_ERROR("sql.sql", "Checking event %u", itr);
        if (CheckOneGameEvent(itr))
        {
            // if the world event is in NEXTPHASE state, and the time has passed to finish this event, then do so
            if (mGameEvent[itr].state == GAMEEVENT_WORLD_NEXTPHASE && mGameEvent[itr].nextstart <= currenttime)
            {
                // set this event to finished, null the nextstart time
                mGameEvent[itr].state = GAMEEVENT_WORLD_FINISHED;
                mGameEvent[itr].nextstart = 0;
                // save the state of this gameevent
                SaveWorldEventStateToDB(itr);
                // queue for deactivation
                if (IsActiveEvent(itr))
                    deactivate.insert(itr);
                // go to next event, this no longer needs an event update timer
                continue;
            }
            if (mGameEvent[itr].state == GAMEEVENT_WORLD_CONDITIONS && CheckOneGameEventConditions(itr))
                // changed, save to DB the gameevent state, will be updated in next update cycle
                SaveWorldEventStateToDB(itr);

            //TC_LOG_DEBUG("misc", "GameEvent %u is active", itr->first);
            // queue for activation
            if (!IsActiveEvent(itr))
                activate.insert(itr);
        }
        else
        {
            //TC_LOG_DEBUG("misc", "GameEvent %u is not active", itr->first);
            // an internal event is started and stopped by its script only
            if (IsActiveEvent(itr) && mGameEvent[itr].state != GAMEEVENT_INTERNAL)
                deactivate.insert(itr);
            else
            {
                if (!isSystemInit)
                {
                    int16 event_nid = (-1) * (itr);
                    // spawn all negative ones for this event
                    GameEventSpawn(event_nid);
                }
            }
        }
        uint32 calcDelay = NextCheck(itr);
        if (calcDelay < nextEventDelay)
            nextEventDelay = calcDelay;
    }
    // now activate the queue
    // a now activated event can contain a spawn of a to-be-deactivated one
    // following the activate - deactivate order, deactivating the first event later will leave the spawn in (wont disappear then reappear clientside)
    // start the event
    // returns true the started event completed
    // in that case, initiate next update in 1 second
    for (auto itr : activate)
        if (StartEvent(itr))
            nextEventDelay = 0;

    for (auto itr : deactivate)
        StopEvent(itr);

    TC_LOG_INFO("gameevent", "Next game event check in %u seconds.", nextEventDelay + 1);
    return (nextEventDelay + 1) * IN_MILLISECONDS;           // Add 1 second to be sure event has started/stopped at next call
}

bool GameEventMgr::IsActiveEvent(uint16 event_id)
{
    return (m_ActiveEvents.find(event_id) != m_ActiveEvents.end());
}

void GameEventMgr::UnApplyEvent(uint16 event_id)
{
    TC_LOG_INFO("gameevent", "GameEvent %u \"%s\" removed.", event_id, mGameEvent[event_id].description.c_str());
    // un-spawn positive event tagged objects
    GameEventUnspawn(event_id);
    // spawn negative event tagget objects
    int16 event_nid = (-1) * event_id;
    GameEventSpawn(event_nid);
    // restore equipment or model
    ChangeEquipOrModel(event_id, false);
    // Remove quests that are events only to non event npc
    UpdateEventQuests(event_id, false);
    // update npcflags in this event
    UpdateEventNPCFlags(event_id);
    // remove vendor items
    UpdateEventNPCVendor(event_id, false);
    // disable worldstate
    UpdateEventWorldState(event_id, false);
    // disable worldquest
    UpdateEventWorldQuest(event_id, false);
    // the timewalking week's buff leaves with it
    if (Timewalking::GetSlot(mGameEvent[event_id].holiday_id) >= 0)
        Timewalking::UpdateAllMarkers();
}

void GameEventMgr::ApplyNewEvent(uint16 event_id)
{
    switch (sWorld->getIntConfig(CONFIG_EVENT_ANNOUNCE))
    {
    case 0:                                             // disable
        break;
    case 1:                                             // announce events
        sWorld->SendWorldText(LANG_EVENTMESSAGE, mGameEvent[event_id].description.c_str());
        break;
    default:
        break;
    }

    TC_LOG_INFO("gameevent", "GameEvent %u \"%s\" started.", event_id, mGameEvent[event_id].description.c_str());

    // spawn positive event tagget objects
    GameEventSpawn(event_id);
    // un-spawn negative event tagged objects
    int16 event_nid = (-1) * event_id;
    GameEventUnspawn(event_nid);
    // Change equipement or model
    ChangeEquipOrModel(event_id, true);
    // Add quests that are events only to non event npc
    UpdateEventQuests(event_id, true);
    // update npcflags in this event
    UpdateEventNPCFlags(event_id);
    // add vendor items
    UpdateEventNPCVendor(event_id, true);
    // enable worldstate
    UpdateEventWorldState(event_id, true);
    // enable worldquest
    UpdateEventWorldQuest(event_id, true);
    // the timewalking week's buff
    if (Timewalking::GetSlot(mGameEvent[event_id].holiday_id) >= 0)
        Timewalking::UpdateAllMarkers();
    // check for seasonal quest reset.
    sWorld->ResetEventSeasonalQuests(event_id);
}

void GameEventMgr::UpdateEventNPCFlags(uint16 event_id)
{
    // go through the creatures whose npcflags are changed in the event
    for (auto& itr : mGameEventNPCFlags[event_id])
    {
        // get the creature data from the low guid to get the entry, to be able to find out the whole guid
        if (CreatureData const* data = sObjectMgr->GetCreatureData(itr.first))
        {
            // if we found the creature, modify its npcflag
            if (Creature* creature = ObjectAccessor::GetObjectInWorld(ObjectGuid::Create<HighGuid::Creature>(data->mapid, data->id, itr.first), static_cast<Creature*>(nullptr)))
            {
                uint32 npcflag = GetNPCFlag(creature);
                uint32 npcflag2 = 0;

                if (const CreatureTemplate* ci = creature->GetCreatureTemplate())
                {
                    npcflag |= ci->npcflag;
                    npcflag2 |= ci->npcflag2;
                }

                creature->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, npcflag);
                creature->SetUInt32Value(UNIT_FIELD_NPC_FLAGS + 1, npcflag2);
            }
        }
    }
}

void GameEventMgr::UpdateEventNPCVendor(uint16 event_id, bool activate)
{
    for (auto& itr : mGameEventVendors[event_id])
    {
        if (activate)
            sObjectMgr->AddVendorItem(itr.entry, itr.item, itr.maxcount, itr.incrtime, itr.ExtendedCost, itr.Type, 0, false);
        else
            sObjectMgr->RemoveVendorItem(itr.entry, itr.item, itr.Type, false);
    }
}

void GameEventMgr::UpdateEventWorldState(uint16 event_id, bool activate)
{
    for (auto& itr : mGameEventWorldState[event_id])
        sWorldStateMgr.SetWorldState(itr.WorldStateID, 0, activate ? itr.Value : 0);
}

void GameEventMgr::UpdateEventWorldQuest(uint16 event_id, bool activate)
{
    for (auto& itr : mGameEventWorldQuest[event_id])
    {
        if (activate)
            sQuestDataStore->GenerateNewWorldQuest(itr.first, itr.second);
        else
            sQuestDataStore->ResetWorldQuest(itr.first);
    }
}

void GameEventMgr::GameEventSpawn(int16 event_id)
{
    int32 internal_event_id = mGameEvent.size() + event_id - 1;

    if (internal_event_id < 0 || internal_event_id >= int32(mGameEventCreatureGuids.size()))
    {
        TC_LOG_ERROR("gameevent", "GameEventMgr::GameEventSpawn attempt access to out of range mGameEventCreatureGuids element %i (size: %zu)",
            internal_event_id, mGameEventCreatureGuids.size());
        return;
    }

    std::set<uint32> NeedReSpawnPool;
    NeedReSpawnPool.clear();

    for (auto& itr : mGameEventCreatureGuids[internal_event_id])
    {
        // Add to correct cell
        if (CreatureData const* data = sObjectMgr->GetCreatureData(itr))
        {
            if (data->pool)
            {
                NeedReSpawnPool.insert(data->pool);
                continue;
            }

            sObjectMgr->AddCreatureToGrid(itr, data);

            // Spawn if necessary (loaded grids only)
            MapEntry const* entry = sMapStore.LookupEntry(data->mapid);
            if (!entry)
                continue;

            Map* map = entry->CanCreatedZone() ? sMapMgr->FindMap(data->mapid, data->zoneId) : sMapMgr->CreateBaseMap(data->mapid);
            if (!map)
                continue;

            // We use spawn coords to spawn
            if (!map->Instanceable() && map->IsGridLoaded(data->posX, data->posY))
            {
                auto* creature = new Creature;
                // TC_LOG_DEBUG("gameevent", "Spawning creature %u", *itr);
                // Added by the map's own thread, like the game objects below: this runs on the world
                // thread, and adding to a map while its thread updates it corrupts the grid.
                if (!creature->LoadCreatureFromDB(itr, map, false))
                    delete creature;
                else
                    map->AddToMapWait(creature);
            }
        }
    }

    if (internal_event_id < 0 || internal_event_id >= int32(mGameEventGameobjectGuids.size()))
    {
        TC_LOG_ERROR("gameevent", "GameEventMgr::GameEventSpawn attempt access to out of range mGameEventGameobjectGuids element %i (size: %zu)",
            internal_event_id, mGameEventGameobjectGuids.size());
        return;
    }

    for (auto& itr : mGameEventGameobjectGuids[internal_event_id])
    {
        // Add to correct cell
        if (GameObjectData const* data = sObjectMgr->GetGOData(itr))
        {
            if (data->pool)
            {
                NeedReSpawnPool.insert(data->pool);
                continue;
            }

            sObjectMgr->AddGameobjectToGrid(itr, data);
            // Spawn if necessary (loaded grids only)
            // this base map checked as non-instanced and then only existed
            MapEntry const* entry = sMapStore.LookupEntry(data->mapid);
            if (!entry)
                continue;

            Map* map = entry->CanCreatedZone() ? sMapMgr->FindMap(data->mapid, data->zoneId) : sMapMgr->CreateBaseMap(data->mapid);
            if (!map)
                continue;

            // We use current coords to unspawn, not spawn coords since creature can have changed grid
            if (!map->Instanceable() && map->IsGridLoaded(data->posX, data->posY))
            {
                GameObject* pGameobject = sObjectMgr->IsStaticTransport(data->id) ? new StaticTransport : new GameObject;
                //TC_LOG_DEBUG("misc", "Spawning gameobject %u", *itr);
                //TODO: find out when it is add to map
                if (!pGameobject->LoadGameObjectFromDB(itr, map, false))
                    delete pGameobject;
                else
                {
                    if (pGameobject->isSpawnedByDefault())
                        map->AddToMapWait(pGameobject);
                }
            }
        }
    }

    if (internal_event_id < 0 || internal_event_id >= int32(mGameEventPoolIds.size()))
    {
        TC_LOG_ERROR("gameevent", "GameEventMgr::GameEventSpawn attempt access to out of range mGameEventPoolIds element %u (size: %zu)",
            internal_event_id, mGameEventPoolIds.size());
        return;
    }

    for (auto& itr : mGameEventPoolIds [internal_event_id])
        sPoolMgr->SpawnPool(itr);

    for (uint32 pool : NeedReSpawnPool)
        sPoolMgr->SpawnPool(pool);
}

void GameEventMgr::AddEventSpawn(uint32 eventId, ObjectGuid const& guid, bool isCreature)
{
    std::lock_guard<std::mutex> guard(_eventSpawnsLock);
    (isCreature ? mGameEventCreatureSpawns : mGameEventGameobjectSpawns)[eventId].push_back(guid);
}

GameEventMgr::ObjectGuidList GameEventMgr::TakeEventSpawns(GameEventObjectGuidMap& spawns, uint32 eventId)
{
    ObjectGuidList taken;
    std::lock_guard<std::mutex> guard(_eventSpawnsLock);
    auto itr = spawns.find(eventId);
    if (itr != spawns.end())
    {
        taken.swap(itr->second);
        spawns.erase(itr);
    }
    return taken;
}

void GameEventMgr::GameEventUnspawn(int16 event_id)
{
    int32 internal_event_id = mGameEvent.size() + event_id - 1;

    if (internal_event_id < 0 || internal_event_id >= int32(mGameEventCreatureGuids.size()))
    {
        TC_LOG_ERROR("gameevent", "GameEventMgr::GameEventUnspawn attempt access to out of range mGameEventCreatureGuids element %i (size: %zu)",
            internal_event_id, mGameEventCreatureGuids.size());
        return;
    }

    std::set<uint32> NeedReSpawnPool;
    NeedReSpawnPool.clear();
    for (auto& itr : mGameEventCreatureGuids[internal_event_id])
    {
        // check if it's needed by another event, if so, don't remove
        if (event_id > 0 && hasCreatureActiveEventExcept(itr, event_id))
            continue;
        // Remove the creature from grid
        if (CreatureData const* data = sObjectMgr->GetCreatureData(itr))
        {
            if (data->pool)
            {
                NeedReSpawnPool.insert(data->pool);
                continue;
            }

            sObjectMgr->RemoveCreatureFromGrid(itr, data);

            if (Creature* creature = ObjectAccessor::GetObjectInWorld(ObjectGuid::Create<HighGuid::Creature>(data->mapid, data->id, itr), static_cast<Creature*>(nullptr)))
                creature->AddDelayedEvent(10, [creature]() -> void {if (creature) creature->AddObjectToRemoveList(); });
        }
    }

    if (event_id > 0)
    {
        for (auto& itr : TakeEventSpawns(mGameEventCreatureSpawns, event_id))
        {
            // Remove the creature from world
            if (Creature* creature = ObjectAccessor::GetObjectInWorld(itr, static_cast<Creature*>(nullptr)))
                creature->AddDelayedEvent(10, [creature]() -> void {if (creature) creature->AddObjectToRemoveList(); });
        }
    }

    if (internal_event_id < 0 || internal_event_id >= int32(mGameEventGameobjectGuids.size()))
    {
        TC_LOG_ERROR("gameevent", "GameEventMgr::GameEventUnspawn attempt access to out of range mGameEventGameobjectGuids element %i (size: %zu)",
            internal_event_id, mGameEventGameobjectGuids.size());
        return;
    }

    for (auto& itr : mGameEventGameobjectGuids[internal_event_id])
    {
        // check if it's needed by another event, if so, don't remove
        if (event_id > 0 && hasGameObjectActiveEventExcept(itr, event_id))
            continue;
        // Remove the gameobject from grid
        if (GameObjectData const* data = sObjectMgr->GetGOData(itr))
        {
            if (data->pool)
            {
                NeedReSpawnPool.insert(data->pool);
                continue;
            }

            sObjectMgr->RemoveGameobjectFromGrid(itr, data);

            if (GameObject* pGameobject = ObjectAccessor::GetObjectInWorld(ObjectGuid::Create<HighGuid::GameObject>(data->mapid, data->id, itr), static_cast<GameObject*>(nullptr)))
                pGameobject->AddDelayedEvent(10, [pGameobject]() -> void {if (pGameobject) pGameobject->AddObjectToRemoveList(); });
        }
    }

    if (event_id > 0)
    {
        for (auto& itr : TakeEventSpawns(mGameEventGameobjectSpawns, event_id))
        {
            // Remove the gameobject from world
            if (GameObject* pGameobject = ObjectAccessor::GetObjectInWorld(itr, static_cast<GameObject*>(nullptr)))
                pGameobject->AddDelayedEvent(10, [pGameobject]() -> void {if (pGameobject) pGameobject->AddObjectToRemoveList(); });
        }
    }

    if (internal_event_id < 0 || internal_event_id >= int32(mGameEventPoolIds.size()))
    {
        TC_LOG_ERROR("gameevent", "GameEventMgr::GameEventUnspawn attempt access to out of range mGameEventPoolIds element %u (size: %zu)", internal_event_id, mGameEventPoolIds.size());
        return;
    }

    for (auto& itr : mGameEventPoolIds [internal_event_id])
    {
        sPoolMgr->DespawnPool(itr);
    }

    for (uint32 pool : NeedReSpawnPool) // respawn
        sPoolMgr->DespawnPool(pool);
}

void GameEventMgr::ChangeEquipOrModel(int16 event_id, bool activate)
{
    for (auto& itr : mGameEventModelEquip[event_id])
    {
        // Remove the creature from grid
        CreatureData const* data = sObjectMgr->GetCreatureData(itr.first);
        if (!data)
            continue;

        // Update if spawned
        if (Creature* creature = ObjectAccessor::GetObjectInWorld(ObjectGuid::Create<HighGuid::Creature>(data->mapid, data->id, itr.first), static_cast<Creature*>(nullptr)))
        {
            if (activate)
            {
                itr.second.equipement_id_prev = creature->GetCurrentEquipmentId();
                itr.second.modelid_prev = creature->GetDisplayId();
                creature->LoadEquipment(itr.second.equipment_id, true);
                if (itr.second.modelid > 0 && itr.second.modelid_prev != itr.second.modelid)
                {
                    CreatureModelInfo const* minfo = sObjectMgr->GetCreatureModelInfo(itr.second.modelid);
                    if (minfo)
                    {
                        creature->SetDisplayId(itr.second.modelid);
                        creature->SetNativeDisplayId(itr.second.modelid);
                        creature->SetFloatValue(UNIT_FIELD_BOUNDING_RADIUS, minfo->bounding_radius);
                        creature->SetFloatValue(UNIT_FIELD_COMBAT_REACH, minfo->combat_reach);
                    }
                }
            }
            else
            {
                creature->LoadEquipment(itr.second.equipement_id_prev, true);
                if (itr.second.modelid_prev > 0 && itr.second.modelid_prev != itr.second.modelid)
                {
                    CreatureModelInfo const* minfo = sObjectMgr->GetCreatureModelInfo(itr.second.modelid_prev);
                    if (minfo)
                    {
                        creature->SetDisplayId(itr.second.modelid_prev);
                        creature->SetNativeDisplayId(itr.second.modelid_prev);
                        creature->SetFloatValue(UNIT_FIELD_BOUNDING_RADIUS, minfo->bounding_radius);
                        creature->SetFloatValue(UNIT_FIELD_COMBAT_REACH, minfo->combat_reach);
                    }
                }
            }
        }
        // now last step: put in data
                                                            // just to have write access to it
        CreatureData& data2 = sObjectMgr->NewOrExistCreatureData(itr.first);
        if (activate)
        {
            data2.displayid = itr.second.modelid;
            data2.equipmentId = itr.second.equipment_id;
        }
        else
        {
            data2.displayid = itr.second.modelid_prev;
            data2.equipmentId = itr.second.equipement_id_prev;
        }
    }
}

bool GameEventMgr::hasCreatureQuestActiveEventExcept(uint32 quest_id, uint16 event_id)
{
    for (auto activeEvent : m_ActiveEvents)
    {
        if (activeEvent != event_id)
            for (auto& itr : mGameEventCreatureQuests[activeEvent])
                if (itr.second == quest_id)
                    return true;
    }
    return false;
}

bool GameEventMgr::hasGameObjectQuestActiveEventExcept(uint32 quest_id, uint16 event_id)
{
    for (auto activeEvent : m_ActiveEvents)
    {
        if (activeEvent != event_id)
            for (auto& itr : mGameEventGameObjectQuests[activeEvent])
                if (itr.second == quest_id)
                    return true;
    }
    return false;
}

bool GameEventMgr::hasCreatureActiveEventExcept(ObjectGuid::LowType const& creature_id, uint16 event_id)
{
    for (auto activeEvent : m_ActiveEvents)
    {
        if (activeEvent != event_id)
        {
            int32 internal_event_id = mGameEvent.size() + activeEvent - 1;
            for (auto& itr : mGameEventCreatureGuids[internal_event_id])
                if (itr == creature_id)
                    return true;
        }
    }
    return false;
}
bool GameEventMgr::hasGameObjectActiveEventExcept(ObjectGuid::LowType const& go_id, uint16 event_id)
{
    for (auto activeEvent : m_ActiveEvents)
    {
        if (activeEvent != event_id)
        {
            int32 internal_event_id = mGameEvent.size() + activeEvent - 1;
            for (auto& itr : mGameEventGameobjectGuids[internal_event_id])
                if (itr == go_id)
                    return true;
        }
    }
    return false;
}

void GameEventMgr::UpdateEventQuests(uint16 event_id, bool activate)
{
    QuestRelList::iterator itr;
    for (itr = mGameEventCreatureQuests[event_id].begin(); itr != mGameEventCreatureQuests[event_id].end(); ++itr)
    {
        QuestRelations* CreatureQuestMap = sQuestDataStore->GetCreatureQuestRelationMap();
        if (activate)                                           // Add the pair(id, quest) to the multimap
            CreatureQuestMap->insert(std::make_pair(itr->first, itr->second));
        else
        {
            if (!hasCreatureQuestActiveEventExcept(itr->second, event_id))
            {
                // Remove the pair(id, quest) from the multimap
                auto qitr = CreatureQuestMap->find(itr->first);
                if (qitr == CreatureQuestMap->end())
                    continue;
                auto lastElement = CreatureQuestMap->upper_bound(itr->first);
                for (; qitr != lastElement; ++qitr)
                {
                    if (qitr->second == itr->second)
                    {
                        CreatureQuestMap->erase(qitr);          // iterator is now no more valid
                        break;                                  // but we can exit loop since the element is found
                    }
                }
            }
        }
    }
    for (itr = mGameEventGameObjectQuests[event_id].begin(); itr != mGameEventGameObjectQuests[event_id].end(); ++itr)
    {
        QuestRelations* GameObjectQuestMap = sQuestDataStore->GetGOQuestRelationMap();
        if (activate)                                           // Add the pair(id, quest) to the multimap
            GameObjectQuestMap->insert(std::make_pair(itr->first, itr->second));
        else
        {
            if (!hasGameObjectQuestActiveEventExcept(itr->second, event_id))
            {
                // Remove the pair(id, quest) from the multimap
                auto qitr = GameObjectQuestMap->find(itr->first);
                if (qitr == GameObjectQuestMap->end())
                    continue;
                auto lastElement = GameObjectQuestMap->upper_bound(itr->first);
                for (; qitr != lastElement; ++qitr)
                {
                    if (qitr->second == itr->second)
                    {
                        GameObjectQuestMap->erase(qitr);        // iterator is now no more valid
                        break;                                  // but we can exit loop since the element is found
                    }
                }
            }
        }
    }
}

GameEventData::GameEventData() : start(1), end(0), nextstart(0), occurence(0), length(0), holiday_id(HOLIDAY_NONE), state(GAMEEVENT_NORMAL)
{
}

bool GameEventData::isValid() const
{
    return length > 0 || state > GAMEEVENT_NORMAL;
}

GameEventMgr::GameEventMgr() : isSystemInit(false)
{
}

GameEventMgr* GameEventMgr::instance()
{
    static GameEventMgr instance;
    return &instance;
}

void GameEventMgr::HandleQuestComplete(uint32 quest_id)
{
    // translate the quest to event and condition
    auto itr = mQuestToEventConditions.find(quest_id);
    // quest is registered
    if (itr != mQuestToEventConditions.end())
    {
        uint16 event_id = itr->second.event_id;
        uint32 condition = itr->second.condition;
        float num = itr->second.num;

        // the event is not active, so return, don't increase condition finishes
        if (!IsActiveEvent(event_id))
            return;

        // not in correct phase, return
        if (mGameEvent[event_id].state != GAMEEVENT_WORLD_CONDITIONS)
            return;

        auto citr = mGameEvent[event_id].conditions.find(condition);
        // condition is registered
        if (citr != mGameEvent[event_id].conditions.end())
        {
            // increase the done count, only if less then the req
            if (citr->second.done < citr->second.reqNum)
            {
                citr->second.done += num;
                // check max limit
                if (citr->second.done > citr->second.reqNum)
                    citr->second.done = citr->second.reqNum;
                // save the change to db
                CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

                CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GAME_EVENT_CONDITION_SAVE);
                stmt->setUInt16(0, event_id);
                stmt->setUInt32(1, condition);
                trans->Append(stmt);

                stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_GAME_EVENT_CONDITION_SAVE);
                stmt->setUInt16(0, event_id);
                stmt->setUInt32(1, condition);
                stmt->setFloat(2, citr->second.done);
                trans->Append(stmt);
                CharacterDatabase.CommitTransaction(trans);
                // check if all conditions are met, if so, update the event state
                if (CheckOneGameEventConditions(event_id))
                {
                    // changed, save to DB the gameevent state
                    SaveWorldEventStateToDB(event_id);
                    // force update events to set timer
                    sWorld->ForceGameEventUpdate();
                }
            }
        }
    }
}

bool GameEventMgr::CheckOneGameEventConditions(uint16 event_id)
{
    for (GameEventConditionMap::const_iterator itr = mGameEvent[event_id].conditions.begin(); itr != mGameEvent[event_id].conditions.end(); ++itr)
        if (itr->second.done < itr->second.reqNum)
            // return false if a condition doesn't match
            return false;
    // set the phase
    mGameEvent[event_id].state = GAMEEVENT_WORLD_NEXTPHASE;
    // set the followup events' start time
    if (!mGameEvent[event_id].nextstart)
    {
        time_t currenttime = GameTime::GetGameTime();
        mGameEvent[event_id].nextstart = currenttime + mGameEvent[event_id].length * 60;
    }
    return true;
}

void GameEventMgr::SaveWorldEventStateToDB(uint16 event_id)
{
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GAME_EVENT_SAVE);
    stmt->setUInt16(0, event_id);
    trans->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_GAME_EVENT_SAVE);
    stmt->setUInt16(0, event_id);
    stmt->setUInt8(1, mGameEvent[event_id].state);
    stmt->setUInt32(2, mGameEvent[event_id].nextstart ? uint32(mGameEvent[event_id].nextstart) : 0);
    trans->Append(stmt);
    CharacterDatabase.CommitTransaction(trans);
}

void GameEventMgr::SendWorldStateUpdate(Player* player, uint16 event_id)
{
    for (GameEventConditionMap::const_iterator itr = mGameEvent[event_id].conditions.begin(); itr != mGameEvent[event_id].conditions.end(); ++itr)
    {
        if (itr->second.done_world_state)
            player->SendUpdateWorldState(itr->second.done_world_state, static_cast<uint32>(itr->second.done));
        if (itr->second.max_world_state)
            player->SendUpdateWorldState(itr->second.max_world_state, static_cast<uint32>(itr->second.reqNum));
    }
}

void GameEventMgr::AddActiveEvent(uint16 event_id)
{
    m_ActiveEvents.insert(event_id);
}

void GameEventMgr::RemoveActiveEvent(uint16 event_id)
{
    m_ActiveEvents.erase(event_id);
}

uint16 GameEventMgr::GetEventIdForQuest(Quest const* quest) const
{
    if (!quest)
        return 0;

    auto itr = _questToEventLinks.find(quest->GetQuestId());
    if (itr == _questToEventLinks.end())
        return 0;

    return itr->second;
}

bool IsHolidayActive(HolidayIds id)
{
    if (id == HOLIDAY_NONE)
        return false;

    GameEventMgr::GameEventDataMap const& events = sGameEventMgr->GetEventMap();
    GameEventMgr::ActiveEvents const& ae = sGameEventMgr->GetActiveEventList();

    for (auto itr : ae)
        if (events[itr].holiday_id == id)
            return true;

    return false;
}

bool IsEventActive(uint16 event_id)
{
    GameEventMgr::ActiveEvents const& ae = sGameEventMgr->GetActiveEventList();
    return ae.find(event_id) != ae.end();
}

uint32 GameEventMgr::GetCountOfRepeatEvent(uint32 event) const
{
    time_t currenttime = GameTime::GetGameTime();
    return ceil(float(currenttime - mGameEvent[event].start) / float(mGameEvent[event].occurence * MINUTE));
}
