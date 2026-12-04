////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
///      Based on TrinityCore code       ///
///   Copyright 2008-2012 TrinityCore    ///
///   <http://www.trinitycore.org/>      ///
///                                      ///
////////////////////////////////////////////

#include "ChallengeMgr.h"
#include "DatabaseEnvFwd.h"
#include "Challenge.h"
#include "DatabaseEnv.h"
#include "GameEventMgr.h"
#include "GameTables.h"
#include "GameTime.h"

// Mythic+ item levels, retail's at each tier: the end-of-run loot and the weekly chest, per key level, as a bonus over
// MYTHIC_PLUS_BASE_ITEM_LEVEL (840), forced through Loot::_needLevel. 7.1 kept 7.0's table; 7.2 and 7.3 stopped at +10
// until their mythic raid was out (Tomb of Sargeras, Antorus), the loot key going to +15 with 7.2.5 and 7.3.5. Above the
// loot key the bonus stays flat: harder keys, same loot.
//
//   Tier          +2         +5         +10        +15        (end of run / weekly chest)
//   7.0, 7.1      845 / 850  850 / 865  865 / 880  865 / 880
//   7.1.5         865 / 875  870 / 885  885 / 900  885 / 905
//   7.2           870 / 875  875 / 890  890 / 905  890 / 905
//   7.2.5         870 / 875  875 / 890  890 / 905  910 / 930
//   7.3           890 / 905  900 / 920  915 / 935  915 / 935
//   7.3.5         890 / 905  900 / 920  915 / 935  940 / 960
static uint32 const endOfRunBonus[5][26]
{
    // 0  1   2   3   4   5   6   7   8   9  10   11   12   13   14   15   16 ... 25
    { 0, 0,  5,  5, 10, 10, 15, 15, 20, 20, 25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25 },
    { 0, 0,  5,  5, 10, 10, 15, 15, 20, 20, 25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25,  25 },
    { 0, 0, 25, 25, 30, 30, 35, 35, 40, 40, 45,  45,  45,  45,  45,  45,  45,  45,  45,  45,  45,  45,  45,  45,  45,  45 },
    { 0, 0, 30, 30, 35, 35, 40, 40, 45, 45, 50,  50,  55,  60,  65,  70,  70,  70,  70,  70,  70,  70,  70,  70,  70,  70 },
    { 0, 0, 50, 50, 55, 60, 65, 65, 70, 70, 75,  80,  85,  90,  95, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 },
};

// the weekly chest (GenerateOploteLoot keeps the best key of the week at the reset)
static uint32 const weeklyChestBonus[5][26]
{
    // 0  1   2   3   4   5   6   7   8   9  10   11   12   13   14   15   16 ... 25
    { 0, 0, 10, 15, 20, 25, 30, 30, 35, 35, 40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40 },
    { 0, 0, 10, 15, 20, 25, 30, 30, 35, 35, 40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40,  40 },
    { 0, 0, 35, 40, 45, 45, 50, 50, 55, 55, 60,  60,  60,  60,  60,  65,  65,  65,  65,  65,  65,  65,  65,  65,  65,  65 },
    { 0, 0, 35, 40, 45, 50, 50, 55, 55, 60, 65,  70,  75,  80,  85,  90,  90,  90,  90,  90,  90,  90,  90,  90,  90,  90 },
    { 0, 0, 65, 70, 75, 80, 80, 85, 85, 90, 95, 100, 105, 110, 115, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120, 120 },
};

static uint32 GetTierIndex()
{
    switch (sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH))
    {
        case PATCH_7_0:   return 0;
        case PATCH_7_1:   return 1;
        case PATCH_7_1_5: return 2;
        case PATCH_7_2:
        case PATCH_7_2_5: return 3;
        default:          return 4;
    }
}

static uint32 GetLootKeyCap()
{
    switch (sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH))
    {
        case PATCH_7_2:
        case PATCH_7_3:   return 10;
        default:          return std::size(endOfRunBonus[0]) - 1;
    }
}

bool ChallengeMember::operator<(const ChallengeMember& i) const
{
    return guid.GetCounter() > i.guid.GetCounter();
}

bool ChallengeMember::operator==(const ChallengeMember& i) const
{
    return guid.GetCounter() == i.guid.GetCounter();
}

ChallengeMgr::ChallengeMgr() = default;

ChallengeMgr::~ChallengeMgr()
{
    for (auto v : _challengeMap)
        delete v.second;

    _challengeMap.clear();
    _challengesOfMember.clear();
    _bestForMap.clear();
}

ChallengeMgr* ChallengeMgr::instance()
{
    static ChallengeMgr instance;
    return &instance;
}

// A higher key beats a faster lower one; the time only breaks ties within a key level
static bool IsBetterRun(ChallengeData const* run, ChallengeData const* best)
{
    if (!best)
        return true;

    if (run->ChallengeLevel != best->ChallengeLevel)
        return run->ChallengeLevel > best->ChallengeLevel;

    return run->RecordTime < best->RecordTime;
}

void ChallengeMgr::CheckBestMapId(ChallengeData* challengeData)
{
    if (!challengeData)
        return;

    if (IsBetterRun(challengeData, _bestForMap[challengeData->ChallengeID]))
        _bestForMap[challengeData->ChallengeID] = challengeData;
}

void ChallengeMgr::CheckBestGuildMapId(ChallengeData* challengeData)
{
    if (!challengeData || !challengeData->GuildID)
        return;

    if (IsBetterRun(challengeData, m_GuildBest[challengeData->GuildID][challengeData->ChallengeID]))
        m_GuildBest[challengeData->GuildID][challengeData->ChallengeID] = challengeData;
}

bool ChallengeMgr::CheckBestMemberMapId(ObjectGuid const& guid, ChallengeData* challengeData)
{
    bool isBest = false;
    if (IsBetterRun(challengeData, _challengesOfMember[guid][challengeData->ChallengeID]))
    {
        _challengesOfMember[guid][challengeData->ChallengeID] = challengeData;
        isBest = true;
    }

    if (!_lastForMember[guid][challengeData->ChallengeID] || _lastForMember[guid][challengeData->ChallengeID]->Date < challengeData->Date)
        _lastForMember[guid][challengeData->ChallengeID] = challengeData;

    _challengeWeekList[guid].insert(challengeData);

    return isBest;
}

std::vector<ObjectGuid> ChallengeMgr::AddChallenge(ChallengeData* challengeData)
{
    std::vector<ObjectGuid> personalBests;
    std::optional<ChallengeData> saved;
    {
        std::unique_lock<std::shared_mutex> lock(_lock);
        _challengeMap[challengeData->ID] = challengeData;
        CheckBestMapId(challengeData);
        CheckBestGuildMapId(challengeData);
        for (ChallengeMember const& member : challengeData->member)
            if (CheckBestMemberMapId(member.guid, challengeData))
                personalBests.push_back(member.guid);

        saved = *challengeData;
    }

    SaveChallengeToDB(*saved);
    return personalBests;
}

void ChallengeMgr::SaveChallengeToDB(ChallengeData const& run)
{
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHALLENGE);
    stmt->setUInt32(0, run.ID);
    stmt->setUInt64(1, run.GuildID);
    stmt->setUInt16(2, run.MapID);
    stmt->setUInt32(3, run.RecordTime);
    stmt->setUInt32(4, run.Date);
    stmt->setUInt8(5, run.ChallengeLevel);
    stmt->setUInt8(6, run.TimerLevel);
    std::ostringstream affixesListIDs;
    for (uint16 affixe : run.Affixes)
        if (affixe)
            affixesListIDs << affixe << ' ';
    stmt->setString(7, affixesListIDs.str());
    stmt->setUInt32(8, run.ChestID);
    stmt->setUInt16(9, run.ChallengeID);
    trans->Append(stmt);

    for (auto const& v : run.member)
    {
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHALLENGE_MEMBER);
        stmt->setUInt32(0, run.ID);
        stmt->setUInt64(1, v.guid.GetCounter());
        stmt->setUInt16(2, v.specId);
        stmt->setUInt32(3, v.ChallengeLevel);
        stmt->setUInt32(4, v.Date);
        stmt->setUInt32(5, v.ChestID);
        trans->Append(stmt);
    }

    CharacterDatabase.CommitTransaction(trans);
}

void ChallengeMgr::LoadFromDB()
{
    // queried before the lock is taken
    QueryResult challengeResult = CharacterDatabase.Query("SELECT `ID`, `GuildID`, `MapID`, `RecordTime`, `Date`, `ChallengeLevel`, `TimerLevel`, `Affixes`, `ChestID`, `ChallengeID` FROM `challenge`");
    QueryResult memberResult = CharacterDatabase.Query("SELECT `id`, `member`, `specID`, `ChallengeLevel`, `Date`, `ChestID` FROM `challenge_member`");
    QueryResult lootResult = CharacterDatabase.Query("SELECT `guid`, `chestListID`, `date`, `ChallengeLevel` FROM `challenge_oplote_loot`");

    std::unique_lock<std::shared_mutex> lock(_lock);

    if (QueryResult& result = challengeResult)
    {
        do
        {
            Field* fields = result->Fetch();

            auto challengeData = new ChallengeData;
            challengeData->ID = fields[0].GetUInt64();
            challengeData->GuildID = fields[1].GetUInt64();
            challengeData->MapID = fields[2].GetUInt16();
            challengeData->RecordTime = fields[3].GetUInt32();
            if (challengeData->RecordTime < 10000)
                challengeData->RecordTime *= IN_MILLISECONDS;
            challengeData->Date = fields[4].GetUInt32();
            challengeData->ChallengeLevel = fields[5].GetUInt8();
            challengeData->TimerLevel = fields[6].GetUInt8();
            challengeData->ChestID = fields[8].GetUInt32();
            challengeData->ChallengeID = fields[9].GetUInt16();
            if (!challengeData->ChallengeID)
                if (MapChallengeModeEntry const* challengeEntry = sDB2Manager.GetChallengeModeByMapID(challengeData->MapID))
                    challengeData->ChallengeID = challengeEntry->ID;

            challengeData->Affixes.fill(0);

            // i never moved: every affix went to slot 0, records kept only the last one after a restart
            uint8 i = 0;
            Tokenizer affixes(fields[7].GetString(), ' ');
            for (auto& affix : affixes)
                if (i < challengeData->Affixes.size())
                    challengeData->Affixes[i++] = atoul(affix);

            _challengeMap[challengeData->ID] = challengeData;
            CheckBestMapId(challengeData);
            CheckBestGuildMapId(challengeData);

        } while (result->NextRow());
    }

    if (QueryResult& result = memberResult)
    {
        do
        {
            Field* fields = result->Fetch();
            ChallengeMember member;
            member.guid = ObjectGuid::Create<HighGuid::Player>(fields[1].GetUInt64());
            member.specId = fields[2].GetUInt16();
            member.ChallengeLevel = fields[3].GetUInt32();
            member.Date = fields[4].GetUInt32();
            member.ChestID = fields[5].GetUInt32();

            auto itr = _challengeMap.find(fields[0].GetUInt64());
            if (itr == _challengeMap.end())
                continue;

            itr->second->member.insert(member);
            CheckBestMemberMapId(member.guid, itr->second);
        } while (result->NextRow());
    }

    for (auto v : _challengeMap)
        if (v.second->member.empty())
            CharacterDatabase.PExecute("DELETE FROM `challenge` WHERE `ID` = '%u';", v.first);

    PruneHistory();

    if (QueryResult& result = lootResult)
    {
        do
        {
            Field* fields = result->Fetch();
            ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());
            OploteLoot& lootOplote = _oploteWeekLoot[guid];
            lootOplote.Date = fields[2].GetUInt32();
            lootOplote.ChallengeLevel = fields[3].GetUInt32();
            lootOplote.needSave = false;
            lootOplote.guid = guid;

            Tokenizer chestLists(fields[1].GetString(), ' ');
            for (auto& chestList : chestLists)
                lootOplote.chestListID.insert(atoul(chestList));

        } while (result->NextRow());
    }

    lock.unlock();

    if (sWorld->getWorldState(WS_CHALLENGE_AFFIXE1_RESET_TIME) == 0)
        GenerateCurrentWeekAffixes();

	if ((sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX1) > 0 && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX1) < 15) &&
		(sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX2) > 0 && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX2) < 15) &&
		(sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX3) > 0 && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX3) < 15))
		GenerateManualAffixes();
}

// Deletes the runs that no record and no weekly chest can reach any more. A run is kept when it is the best of the
// realm, of a guild or of a member for a dungeon, the last one of a member, or recent enough for a chest (the week
// of the last reset and the one before, never less than two weeks): the records and the stats shown are the same.
void ChallengeMgr::PruneHistory()
{
    uint32 const lastReset = sWorld->getWorldState(WS_CHALLENGE_LAST_RESET_TIME);
    if (!lastReset)
        return;

    time_t const keepFrom = std::min<time_t>(time_t(lastReset) - 7 * DAY, GameTime::GetGameTime() - 14 * DAY);

    std::unordered_set<ChallengeData*> kept;
    for (auto const& v : _bestForMap)
        kept.insert(v.second);
    for (auto const& guild : m_GuildBest)
        for (auto const& v : guild.second)
            kept.insert(v.second);
    for (auto const& member : _challengesOfMember)
        for (auto const& v : member.second)
            kept.insert(v.second);
    for (auto const& member : _lastForMember)
        for (auto const& v : member.second)
            kept.insert(v.second);
    for (auto const& v : _challengeMap)
        if (time_t(v.second->Date) >= keepFrom)
            kept.insert(v.second);

    if (kept.size() == _challengeMap.size())
        return;

    std::unordered_set<ChallengeData*> removed;
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    std::string ids;
    uint32 inList = 0;
    auto flush = [&]()
    {
        if (ids.empty())
            return;

        trans->PAppend("DELETE FROM `challenge_member` WHERE `id` IN (%s)", ids.c_str());
        trans->PAppend("DELETE FROM `challenge` WHERE `ID` IN (%s)", ids.c_str());
        ids.clear();
        inList = 0;
    };

    for (auto itr = _challengeMap.begin(); itr != _challengeMap.end();)
    {
        if (kept.count(itr->second))
        {
            ++itr;
            continue;
        }

        removed.insert(itr->second);
        ids += (ids.empty() ? "" : ",") + std::to_string(itr->first);
        if (++inList >= 500)
            flush();

        itr = _challengeMap.erase(itr);
    }
    flush();
    CharacterDatabase.CommitTransaction(trans);

    // _challengeWeekList holds every loaded run, the removed ones included
    for (auto itr = _challengeWeekList.begin(); itr != _challengeWeekList.end();)
    {
        for (auto run = itr->second.begin(); run != itr->second.end();)
        {
            if (removed.count(*run))
                run = itr->second.erase(run);
            else
                ++run;
        }

        if (itr->second.empty())
            itr = _challengeWeekList.erase(itr);
        else
            ++itr;
    }

    for (ChallengeData* run : removed)
        delete run;

    TC_LOG_INFO("server.loading", ">> Mythic+ history: %zu old runs removed, %zu kept", removed.size(), _challengeMap.size());
}

std::optional<ChallengeData> ChallengeMgr::BestServerChallenge(uint16 ChallengeID) const
{
    std::shared_lock<std::shared_mutex> lock(_lock);
    auto itr = _bestForMap.find(ChallengeID);
    if (itr == _bestForMap.end() || !itr->second)
        return std::nullopt;

    return *itr->second;
}

std::optional<ChallengeData> ChallengeMgr::BestGuildChallenge(ObjectGuid::LowType const& GuildID, uint16 ChallengeID) const
{
    if (!GuildID)
        return std::nullopt;

    std::shared_lock<std::shared_mutex> lock(_lock);
    auto guild = m_GuildBest.find(GuildID);
    if (guild == m_GuildBest.end())
        return std::nullopt;

    auto itr = guild->second.find(ChallengeID);
    if (itr == guild->second.end() || !itr->second)
        return std::nullopt;

    return *itr->second;
}

std::optional<ChallengeData> ChallengeMgr::BestForMemberMap(ObjectGuid const& guid, uint32 ChallengeID) const
{
    std::shared_lock<std::shared_mutex> lock(_lock);
    auto member = _challengesOfMember.find(guid);
    if (member == _challengesOfMember.end())
        return std::nullopt;

    auto itr = member->second.find(ChallengeID);
    if (itr == member->second.end() || !itr->second)
        return std::nullopt;

    return *itr->second;
}

std::vector<MemberMapStat> ChallengeMgr::GetMapStatsForMember(ObjectGuid const& guid) const
{
    std::vector<MemberMapStat> stats;

    std::shared_lock<std::shared_mutex> lock(_lock);
    auto last = _lastForMember.find(guid);
    if (last == _lastForMember.end())
        return stats;

    auto best = _challengesOfMember.find(guid);
    for (auto const& v : last->second)
    {
        if (!v.second)
            continue;

        MemberMapStat stat{ *v.second, v.second->RecordTime };
        if (best != _challengesOfMember.end())
        {
            auto run = best->second.find(v.second->ChallengeID);
            if (run != best->second.end() && run->second)
                stat.bestRecordTime = run->second->RecordTime;
        }

        stats.push_back(std::move(stat));
    }

    return stats;
}

void ChallengeMgr::GenerateCurrentWeekAffixes(time_t weekTime)
{
    // affixes set by hand in worldserver.conf hold for every week, not only until the first reset
    if (HasManualAffixes())
    {
        GenerateManualAffixes();
        return;
    }

    uint32 affixes[12][3] =
    {
        { Raging, Volcanic, Tyrannical},
        { Teeming, FelExplosives, Fortified},
        { Bolstering, Grievous, Tyrannical},
        { Sanguine, Volcanic, Fortified},
        { Bursting, Skittish, Tyrannical},
        { Teeming, Quaking, Fortified},
        { Raging, Necrotic, Tyrannical},
        { Bolstering, Skittish, Fortified},
        { Teeming, Necrotic, Tyrannical},
        { Sanguine, Grievous, Fortified},
        { Bolstering, FelExplosives, Tyrannical},
        { Bursting, Quaking, Fortified},
    };

    auto weekContainer = affixes[GetActiveAffixe(weekTime)];

    sWorld->setWorldState(WS_CHALLENGE_AFFIXE1_RESET_TIME, weekContainer[0]);
    sWorld->setWorldState(WS_CHALLENGE_AFFIXE2_RESET_TIME, weekContainer[1]);
    sWorld->setWorldState(WS_CHALLENGE_AFFIXE3_RESET_TIME, weekContainer[2]);
}

void ChallengeMgr::GenerateManualAffixes()
{
	sWorld->setWorldState(WS_CHALLENGE_AFFIXE1_RESET_TIME, sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX1));
	sWorld->setWorldState(WS_CHALLENGE_AFFIXE2_RESET_TIME, sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX2));
	sWorld->setWorldState(WS_CHALLENGE_AFFIXE3_RESET_TIME, sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX3));
}

// The rotation week at a given time, from game events 126 to 137 (one per week, 12 weeks). Now when no time is given.
uint8 ChallengeMgr::GetActiveAffixe(time_t at)
{
    if (!at)
        at = GameTime::GetGameTime();

    GameEventMgr::GameEventDataMap const& events = sGameEventMgr->GetEventMap();
    for (uint8 week = 0; week < 12; ++week)
    {
        uint16 const eventId = 126 + week;
        if (eventId >= events.size())
            break;

        GameEventData const& event = events[eventId];
        if (event.occurence && event.start < at && at < event.end && (at - event.start) % (event.occurence * MINUTE) < event.length * MINUTE)
            return week;
    }

    return 0;
}

bool ChallengeMgr::HasManualAffixes()
{
    return sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX1) > 0 && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX1) < 15
        && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX2) > 0 && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX2) < 15
        && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX3) > 0 && sWorld->getIntConfig(CONFIG_CHALLENGE_MANUAL_AFFIX3) < 15;
}

bool ChallengeMgr::HasOploteLoot(ObjectGuid const& guid) const
{
    std::shared_lock<std::shared_mutex> lock(_lock);
    return _oploteWeekLoot.find(guid) != _oploteWeekLoot.end();
}

std::optional<OploteLoot> ChallengeMgr::FindOploteLoot(ObjectGuid const& guid) const
{
    std::shared_lock<std::shared_mutex> lock(_lock);
    auto itr = _oploteWeekLoot.find(guid);
    if (itr == _oploteWeekLoot.end())
        return std::nullopt;

    return itr->second;
}

void ChallengeMgr::SaveOploteLootToDB()
{
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        for (auto const& v : _oploteWeekLoot)
        {
            if (v.second.needSave)
            {
                auto stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHALLENGE_OPLOTE_LOOT);
                stmt->setUInt32(0, v.second.guid.GetCounter());
                std::ostringstream chestLists;
                for (uint32 chestList : v.second.chestListID)
                    if (chestList)
                        chestLists << chestList << ' ';
                stmt->setString(1, chestLists.str());
                stmt->setUInt32(2, v.second.Date);
                stmt->setUInt32(3, v.second.ChallengeLevel);
                trans->Append(stmt);
            }
        }
    }

    CharacterDatabase.CommitTransaction(trans);
}

void ChallengeMgr::DeleteOploteLoot(ObjectGuid const& guid)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHALLENGE_OPLOTE_LOOT_BY_GUID);
    stmt->setUInt32(0, guid.GetCounter());
    CharacterDatabase.Execute(stmt);

    std::unique_lock<std::shared_mutex> lock(_lock);
    _oploteWeekLoot.erase(guid);
}

void ChallengeMgr::GenerateOploteLoot(bool manual)
{
    // synchronous query, before the lock
    CharacterDatabase.Query("DELETE FROM challenge_oplote_loot WHERE date <= UNIX_TIMESTAMP()");

    std::unique_lock<std::shared_mutex> lock(_lock);
    TC_LOG_DEBUG("challenge", "GenerateOploteLoot manual %u _challengeWeekList %zu", manual, _challengeWeekList.size());

    _oploteWeekLoot.clear();

    for (auto const& c : _challengeWeekList)
    {
        for (auto const& v : c.second)
        {
            if (manual && (v->Date > sWorld->getWorldState(WS_CHALLENGE_LAST_RESET_TIME) || v->Date < (sWorld->getWorldState(WS_CHALLENGE_LAST_RESET_TIME) - (7 * DAY))))
                continue;

            if (!manual && (v->Date > sWorld->getWorldState(WS_CHALLENGE_KEY_RESET_TIME) || v->Date < sWorld->getWorldState(WS_CHALLENGE_LAST_RESET_TIME)))
                continue;

            if (!v->ChestID)
                continue;

            auto itr = _oploteWeekLoot.find(c.first);
            if (itr != _oploteWeekLoot.end())
            {
                if (itr->second.ChallengeLevel < v->ChallengeLevel)
                    itr->second.ChallengeLevel = v->ChallengeLevel;

                itr->second.chestListID.insert(v->ChestID);
            }
            else
            {
                OploteLoot& lootOplote = _oploteWeekLoot[c.first];
                lootOplote.Date = sWorld->getNextChallengeKeyReset();
                lootOplote.ChallengeLevel = v->ChallengeLevel;
                lootOplote.needSave = true;
                lootOplote.guid = c.first;
                lootOplote.chestListID.insert(v->ChestID);
            }
        }
    }
    _challengeWeekList.clear();
    lock.unlock();

    SaveOploteLootToDB();
}

bool ChallengeMgr::GetStartPosition(uint32 mapID, float& x, float& y, float& z, float& o, ObjectGuid OwnerGuid)
{
    uint32 WorldSafeLocID = 0;
    switch (mapID)
    {
        case 1493:
            WorldSafeLocID = 5105;
            break;
        case 1477:
            WorldSafeLocID = 5098;
            break;
        case 1466:
            WorldSafeLocID = 5334;
            break;
        case 1501:
            WorldSafeLocID = 5352;
            break;
        case 1492:
            WorldSafeLocID = 5102;
            break;
        case 1544:
            WorldSafeLocID = 5293;
            break;
        case 1456:
            WorldSafeLocID = 5100;
            break;
        case 1571:
            WorldSafeLocID = 5432;
            break;
        case 1516:
            WorldSafeLocID = 5194;
            break;
        case 1458:
            WorldSafeLocID = 5355;
            break;
        case 1651:
        {
            uint16 keyChallengeId = 0;
            if (ObjectAccessor::WithPlayer(OwnerGuid, [&keyChallengeId](Player* keyOwner) { keyChallengeId = keyOwner->m_challengeKeyInfo.ID; }))
            {
                if (keyChallengeId == 227)
                    WorldSafeLocID = 6022; // 7.2 Karazhan - Challenge Mode Start (Lower Karazhan)
                else
                    WorldSafeLocID = 6023; // 7.2 Karazhan - Challenge Mode Start (Upper Karazhan)
            }
            break;
        }
        case 1677:  // Cathedral of Eternal Night
            WorldSafeLocID = 5891;
            break;
        case 1753:  // Seat of the Triumvirate
            WorldSafeLocID = 6113;
            break;
        default:
            break;
    }
    if (WorldSafeLocID == 0)
        return false;

    if (WorldSafeLocsEntry const* entry = sWorldSafeLocsStore.LookupEntry(WorldSafeLocID))
    {
        x = entry->Loc.X;
        y = entry->Loc.Y;
        z = entry->Loc.Z;
        o = entry->Loc.O * M_PI / 180.0f;
        return true;
    }
    return false;
}

// Mythic+ creature scaling.
//
// Retail's slope of each time, compounded per key level (a key of level N is worth base^(N-1)): 8% at the Legion
// launch, 10% from 7.2.5 (tier 7.2). The client GameTables only hold the 7.2.5 one.
static float ComputeScalar(uint32 challengeLevel)
{
    if (challengeLevel < 2)
        return 1.0f;

    float const base = sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH) >= PATCH_7_2 ? 1.10f : 1.08f;
    return std::pow(base, float(challengeLevel - 1));
}

float ChallengeMgr::GetHealthScalar(uint32 challengeLevel)
{
    return ComputeScalar(challengeLevel);
}

float ChallengeMgr::GetDamageScalar(uint32 challengeLevel)
{
    return ComputeScalar(challengeLevel);
}

uint32 ChallengeMgr::GetChallengeMapPatch(uint32 mapID)
{
    switch (mapID)
    {
        case 1651: // Return to Karazhan, split into Lower and Upper for Mythic+ in 7.2
        case 1677: // Cathedral of Eternal Night
            return PATCH_7_2;
        case 1753: // Seat of the Triumvirate
            return PATCH_7_3;
        default:
            return PATCH_7_0;
    }
}

// Dungeon of a new keystone, drawn among those the content tier has opened: keys used to land on
// dungeons of later patches. excludeID is the previous dungeon of a failed key, which must change.
uint32 ChallengeMgr::SelectRandomChallengeID(uint32 excludeID /*= 0*/)
{
    std::vector<uint32> const& ids = sDB2Manager.GetChallngeMaps();
    std::vector<double> const& weights = sDB2Manager.GetChallngesWeight();
    bool weighted = sWorld->getIntConfig(CONFIG_WEIGHTED_MYTHIC_KEYSTONE) != 0;
    uint32 patch = sWorld->getIntConfig(CONFIG_LEGION_ENABLED_PATCH);

    std::vector<uint32> pool;
    std::vector<double> poolWeights;
    for (size_t i = 0; i < ids.size(); ++i)
    {
        // a zero weight marks a map that is not a Legion Mythic+ dungeon
        MapChallengeModeEntry const* entry = sMapChallengeModeStore.LookupEntry(ids[i]);
        if (!entry || ids[i] == excludeID || i >= weights.size() || weights[i] <= 0.0 || patch < GetChallengeMapPatch(entry->MapID))
            continue;

        pool.push_back(ids[i]);
        poolWeights.push_back(weighted ? weights[i] : 1.0);
    }

    if (pool.empty())
        return excludeID;

    return *Trinity::Containers::SelectRandomWeightedContainerElement(pool, poolWeights);
}

// Key handed by the weekly chest: the best key of the week minus one, +2 at least
uint8 ChallengeMgr::GetKeyLevelAfterChest(uint32 bestLevel)
{
    return bestLevel > 2 ? uint8(std::min<uint32>(bestLevel - 1, 255)) : 2;
}

// A week without a completed key costs two levels, never below +2
uint8 ChallengeMgr::GetDecayedKeyLevel(uint8 level)
{
    return uint8(std::max<int32>(int32(level) - CHALLENGE_KEY_WEEKLY_DECAY, 2));
}

// Weekly reset of the keys of offline players, in the database. Online players are done in memory by
// Player::ApplyWeeklyChallengeKeyReset, and left out here so that their next save does not decay twice.
void ChallengeMgr::ApplyWeeklyKeyReset(std::unordered_set<ObjectGuid::LowType> const& onlineGuids)
{
    std::string online;
    for (ObjectGuid::LowType guid : onlineGuids)
        online += (online.empty() ? "" : ",") + std::to_string(guid);

    std::string const keyFilter = online.empty() ? "" : " WHERE guid NOT IN (" + online + ")";
    std::string const itemFilter = online.empty() ? "" : " AND owner_guid NOT IN (" + online + ")";

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    // every key goes; only the level of the next one is kept, decayed for a week without a completed key
    trans->PAppend("UPDATE challenge_key SET ID = 0, Level = GREATEST(2, CAST(Level AS SIGNED) - %u), KeyIsCharded = 1, InstanceID = 0%s",
        uint32(CHALLENGE_KEY_WEEKLY_DECAY), keyFilter.c_str());
    trans->PAppend("DELETE FROM item_instance WHERE itemEntry = 138019%s", itemFilter.c_str());

    std::vector<std::pair<ObjectGuid::LowType, uint32>> bestKeys;
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        for (auto const& itr : _oploteWeekLoot)
            bestKeys.emplace_back(itr.first.GetCounter(), itr.second.ChallengeLevel);
    }

    // a completed key this week: the next key is the best one minus one, without decay
    for (auto const& itr : bestKeys)
    {
        ObjectGuid::LowType guid = itr.first;
        if (onlineGuids.count(guid))
            continue;

        uint32 level = GetKeyLevelAfterChest(itr.second);
        trans->PAppend("INSERT INTO challenge_key (guid, ID, Level, KeyIsCharded) VALUES (" UI64FMTD ", 0, %u, 1) "
            "ON DUPLICATE KEY UPDATE ID = 0, Level = %u, KeyIsCharded = 1, InstanceID = 0", guid, level, level);
    }

    CharacterDatabase.CommitTransaction(trans);
}

uint32 ChallengeMgr::GetLootTreeMod(int32& levelBonus, uint32& challengeLevel, Challenge* challenge)
{
    auto isOplote = bool(challenge == nullptr);
    if (challenge)
        challengeLevel = std::min(challenge->GetChallengeLevel(), 25u);

    uint32 const leveling = std::min<uint32>(challengeLevel, GetLootKeyCap());
    levelBonus = (isOplote ? weeklyChestBonus : endOfRunBonus)[GetTierIndex()][leveling];

    return 16;
}

uint32 ChallengeMgr::GetCAForLoot(Challenge* const challenge, uint32 goEntry)
{
    if (!challenge)
        return 0;

    switch (challenge->_mapID)
    {
        case 1492: // Maw of Souls
        {
            // Lesser Dungeons
            switch (challenge->GetChallengeLevel())
            {
                case 0:
                case 1:
                    return 0;
                case 2:
                case 3:
                    return 147398;
                case 4:
                case 5:
                case 6:
                    return 147399;
                case 7:
                case 8:
                case 9:
                    return 147400;
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    return 147401;
                case 15:
                default:
                    return 147719;
            }
        }
        case 1493: // Vault of the Wardens
        case 1466: // Darkheart Thicket
        case 1501: // Black Rook Hold
        case 1544: // Assault on Violet Hold
        case 1456: // Eye of Azshara
        case 1571: // Court of Stars
        case 1458: // Neltharion's Lair
        case 1651: // Karazhan
        case 1677: // Cathedral of Eternal Night
        case 1753: // Seat of the Triumvirate
        {
            // Regular Dungeons
            switch (challenge->GetChallengeLevel())
            {
                case 0:
                case 1:
                    return 0;
                case 2:
                case 3:
                    return 147402;
                case 4:
                case 5:
                case 6:
                    return 147403;
                case 7:
                case 8:
                case 9:
                    return 147404;
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    return 147405;
                case 15:
                default:
                    return 147718;
            }
        }
        case 1516: // The Arcway
        case 1477: // Halls of Valor
        {
            // Greater Dungeons
            switch (challenge->GetChallengeLevel())
            {
                case 0:
                case 1:
                    return 0;
                case 2:
                case 3:
                    return 147406;
                case 4:
                case 5:
                case 6:
                    return 147407;
                case 7:
                case 8:
                case 9:
                    return 147408;
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    return 147409;
                case 15:
                default:
                    return 147720;
            }
        }
        default:
            break;
    }

    return 0;
}

uint32 ChallengeMgr::GetBigCAForLoot(Challenge* const challenge, uint32 goEntry, uint32& count)
{
    if (!challenge || challenge->GetChallengeLevel() <= 10)
        return 0;

    if (challenge->GetChallengeLevel() >= 15)
        count = challenge->GetChallengeLevel() - 15;
    else
        count = challenge->GetChallengeLevel() - 10;

    switch (challenge->_mapID)
    {
        case 1492: // Maw of Souls
        {
            // Lesser Dungeons
            return 147808; // Lesser Adept's Spoils
        }
        case 1493: // Vault of the Wardens
        case 1466: // Darkheart Thicket
        case 1501: // Black Rook Hold
        case 1544: // Assault on Violet Hold
        case 1456: // Eye of Azshara
        case 1571: // Court of Stars
        case 1458: // Neltharion's Lair
        case 1651: // Karazhan
        case 1677: // Cathedral of Eternal Night
        case 1753: // Seat of the Triumvirate
        {
            // Regular Dungeons
            return 147809; // Adept's Spoils
        }
        case 1516: // The Arcway
        case 1477: // Halls of Valor
        {
            // Greater Dungeons
            return 147810; // Greater Adept's Spoils
        }
        default:
            break;
    }

    return 0;
}

uint32 ChallengeMgr::GetCAForOplote(uint32 challengeLevel)
{
    switch (challengeLevel)
    {
        // Is bug???
        case 0:
        case 1:
            return 0;
        case 2:
        case 3:
            return 147551;
        case 4:
        case 5:
        case 6:
            return 147550;
        case 7:
        case 8:
        case 9:
            return 147549;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            return 147548;
        default: // 15+
            return 147721;
    }
}


uint32 ChallengeMgr::GetBigCAForOplote(uint32 challengeLevel, uint32& count)
{
    if (challengeLevel <= 10)
        return 0;

    if (challengeLevel >= 15)
        count = challengeLevel - 15;
    else
        count = challengeLevel - 10;

    return 147819;
}

float ChallengeMgr::GetChanceItem(uint8 mode, uint32 challengeLevel)
{
    float base_chance = 200.0f;
    float add_chance = 0.0f;

    // Patch 7.2.5: 40% more per key level above 15, rolling over past 100% (4 items at +20, 5 in time)
    if (challengeLevel > 15)
        add_chance += (challengeLevel - 15) * 40.0f;

    switch (mode)
    {
        case CHALLENGE_TIMER_LEVEL_3: /// 3 chests + 3 levels
        case CHALLENGE_TIMER_LEVEL_2: /// 2 chests + 2 levels
        case CHALLENGE_TIMER_LEVEL_1: /// 1 chest + 1 level
            base_chance += 100.0f; // 300% is 3 items
            break;
        case CHALLENGE_NOT_IN_TIMER:  /// 0 chest
            base_chance += 0.0f; // 200% is 2 items
            break;
        default:
            break;
    }

    base_chance += add_chance;

    return base_chance;
}

bool ChallengeMgr::IsChest(uint32 goEntry)
{
    switch (goEntry)
    {
        case 252674: // Vault of the Wardens 100-110
        case 252677: // Black Rook Hold Dungeon 100-110
        case 252686: // Court of Stars 110
        case 252668: // Dark Heart Thicket 100-110
        case 252665: // Eye of Azshara 100-110
        case 252056: // Halls of Valor 100-110
        case 252680: // Maw of Souls 100-110
        case 252671: // Neltharions Lair 100-110
        case 252683: // The Arcway 100-110
        case 269852: // Lower Return to Karazhan 110
        case 269871: // Upper Return to Karazhan 110
        case 269843: // Cathedral of Eternal Night
        case 272689: // Seat of the Triumvirate
            return true;
        default:
            break;
    }

    return false;
}

bool ChallengeMgr::IsDoor(uint32 goEntry)
{
    switch (goEntry)
    {
        case 211989:
        case 211991:
        case 212972:
        case 211992:
        case 211988:
        case 212282:
        case 212387:
        case 239323:
        case 239408:
            return true;
        default:
            break;
    }

    return false;
}
