////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
////////////////////////////////////////////

/*
    Lightforged Draenei allied race: the Forge of Aeons scenario (quest 49266, scenario 1434, map 1774).
*/

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "InstanceScript.h"
#include "Conversation.h"
#include "GameObjectAI.h"
#include "ObjectMgr.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "SmartScriptMgr.h"
#include <deque>
#include <map>

enum ForgeOfAeons
{
    MAP_FORGE_OF_AEONS          = 1774,

    NPC_TPAARTOS                = 127827,
    NPC_TPAARTOS_MEMORY         = 128030,
    NPC_CRYSTAL                 = 128036,
    NPC_CRYSTAL_FURY            = 128038,
    NPC_SWAMP_SERPENT           = 128115,
    NPC_TERROR                  = 128427,
    NPC_TPAARTOS_THE_FALLEN     = 127924,
    NPC_LIGHTFORGED_BEACON      = 127964,

    GO_ARK                      = 277198,
    GO_TREASURE                 = 277424,

    STEP_THE_CAVE               = 0,
    STEP_UNWELCOME_REMINDER     = 1,
    STEP_EMPATHY                = 2,
    STEP_SADNESS                = 3,
    STEP_COMFORT                = 4,
    STEP_THE_SERPENT            = 5,
    STEP_REFUGE                 = 6,
    STEP_SEARCH                 = 7,
    STEP_FURY                   = 8,
    STEP_SHADOWS                = 9,
    STEP_HIDDEN                 = 10,
    STEP_OUT_OF_SIGHT           = 11,
    STEP_POSSIBILITIES          = 12,
    STEP_DARK_OFFER             = 13,
    STEP_DECLINE                = 14,
    STEP_ASPECTS                = 15,
    STEP_DEMISE                 = 16,

    EVENT_FOLLOWED_TPAARTOS     = 60907,
    EVENT_FINAL_BOSS            = 60893,

    SPELL_TPAARTOS_DIG          = 68442,
    SPELL_LIGHT_BURST           = 255191,
    SPELL_LIGHTFORGED           = 255084,
    SPELL_LIGHTS_JUDGMENT       = 152821,

    DATA_RESUME                 = 100,
    DATA_CRYSTAL_FREED          = 1
};

enum TpaartosTexts
{
    SAY_DARK_OFFER_DOUBT        = 5,
    SAY_OTHER_CHILDREN          = 7,
    SAY_REMEMBERS_A_PLACE       = 8,
    SAY_FOUND_A_PLACE_TO_HIDE   = 9,
    SAY_WORTHY                  = 10,
    SAY_DARKNESS_WILL_NOT       = 11,
    SAY_ASPECT_FIRST            = 12,   // 12 to 17, one per aspect freed
    SAY_ENOUGH                  = 18,
    SAY_LIGHT_WITH_TPAARTOS     = 19
};

enum TpaartosEvents
{
    EVENT_AFTER_TERROR_DIG      = 1,
    EVENT_AFTER_TERROR_OPEN,
    EVENT_AFTER_TERROR_LEAVE,
    EVENT_AFTER_DARK_OFFER,
    EVENT_AFTER_ASPECT,
    EVENT_FALLEN_LIGHT,
    EVENT_FALLEN_LAST_PATH
};

uint32 const PATH_FIRST                  = 127827;
uint32 const PATH_BASE                   = 12782700;  // + 0 to 18

Position const SerpentPos       = { 3467.09f, -604.663f, 15.9951f, 0.380166f };
Position const TerrorPos        = { 3378.88f, -123.677f, -9.47466f, 1.03354f };
// conversation_actor.duration, rounded up
std::map<uint32, uint32> const ConversationLength =
{
    { 6092, 6000 }, { 6385, 6100 }, { 6386, 6400 }, { 6391, 7800 }, { 6392, 9100 },
    { 6395, 9000 }, { 6396, 7500 }, { 6398, 9600 }
};

Position const CrystalPos       = { 3503.14f, -436.938f, -9.9f, 4.36366f };
Position const BeaconPos        = { 3133.08f, -637.898f, -107.338f, 3.52056f };
Position const ScenarioStartPos = { 3494.7f, -779.5f, 41.75f, 0.6f };
Position const ForgeSafeLoc = { 3400.5f, -607.3f, 20.8f, 1.5f };

Position const ResumePos[] =
{
    { 3409.81f, -770.484f, 37.4682f, 0.0f },    // the cave
    { 3463.0f, -774.7f, 40.7f, 0.0f },          // unwelcome reminder
    { 3496.4f, -777.5f, 41.9f, 0.0f },          // empathy
    { 3479.2f, -744.4f, 39.7f, 0.0f },          // sadness
    { 3492.0f, -595.9f, 18.5f, 0.0f },          // comfort
    { 3492.0f, -595.9f, 18.5f, 0.0f },          // the serpent
    { 3525.3f, -514.5f, 20.5f, 0.0f },          // refuge
    { 3498.2f, -445.7f, -10.0f, 0.0f },         // search
    { 3498.2f, -445.7f, -10.0f, 0.0f },         // fury
    { 3523.1f, -523.1f, 22.2f, 0.0f },          // shadows
    { 3398.9f, -190.0f, 21.4f, 0.0f },          // hidden
    { 3380.4f, -136.5f, -8.8f, 0.0f },          // out of sight
    { 3377.9f, -152.6f, -5.6f, 0.0f },          // possibilities
    { 3297.6f, -434.7f, 15.6f, 0.0f },          // dark offer
    { 3228.2f, -596.1f, 15.9f, 0.0f },          // decline
    { 3233.8f, -613.9f, -9.5f, 0.0f },          // aspects
    { 3144.0f, -641.4f, -107.9f, 0.0f }         // demise
};

// an event object walked through again must not send him back
uint32 const DataDoneBefore[][3] =
{
    { 0, 0, 0 },    // the cave
    { 1, 0, 0 },    // unwelcome reminder
    { 2, 0, 0 },    // empathy
    { 3, 0, 0 },    // sadness
    { 4, 0, 0 },    // comfort
    { 0, 0, 0 },    // the serpent
    { 5, 0, 0 },    // refuge
    { 6, 8, 0 },    // search
    { 0, 0, 0 },    // fury
    { 7, 0, 0 },    // shadows
    { 0, 0, 0 },    // hidden
    { 9, 0, 0 },    // out of sight
    { 10, 0, 0 },   // possibilities
    { 0, 0, 0 },    // dark offer
    { 11, 0, 0 },   // decline
    { 12, 0, 0 },   // aspects
    { 13, 14, 15 }  // demise (16 to 18 below)
};

static uint8 GetForgeStep(Map const* map)
{
    if (Scenario* scenario = sScenarioMgr->GetScenario(map->GetInstanceId()))
        return uint8(scenario->GetCurrentStep());
    return STEP_THE_CAVE;
}

static void StartConversationForPlayers(WorldObject* source, uint32 conversationId, float range)
{
    std::list<Player*> players;
    source->GetPlayerListInGrid(players, range);
    for (Player* player : players)
    {
        auto conversation = new Conversation;
        if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), conversationId, player, nullptr, player->GetPosition()))
            delete conversation;
    }
}

static void CreditPlayers(WorldObject* source, uint32 eventId, float range)
{
    std::list<Player*> players;
    source->GetPlayerListInGrid(players, range);
    for (Player* player : players)
        player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, eventId, 0, 0, nullptr, true);
}

// 127827 - T'paartos
struct npc_forge_of_aeons_tpaartos : public ScriptedAI
{
    explicit npc_forge_of_aeons_tpaartos(Creature* creature) : ScriptedAI(creature) { }

    EventMap _events;
    std::set<uint32> _received;
    std::deque<uint32> _aspectsFreed;
    // his lines talked over the Ancestral Guide's conversations
    std::deque<uint8> _pendingLines;
    uint32 _quietMs = 0;
    std::vector<Position> _path;
    uint32 _pathId = 0;
    uint32 _pathPoint = 0;
    bool _resumed = false;
    bool _waitingForPlayer = false;
    uint32 _waitCheckTimer = 1000;

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Quiet(uint32 ms)
    {
        _quietMs = std::max(_quietMs, ms);
    }

    void Say(uint8 group)
    {
        if (_quietMs)
            _pendingLines.push_back(group);
        else
            Talk(group);
    }

    void Converse(uint32 conversationId, float range)
    {
        StartConversationForPlayers(me, conversationId, range);
        auto itr = ConversationLength.find(conversationId);
        Quiet(itr != ConversationLength.end() ? itr->second : 6000);
    }

    void StartPath(uint32 pathId, bool run)
    {
        _path.clear();
        _pathId = pathId;
        _pathPoint = 0;
        _waitingForPlayer = false;

        WPPath* path = sSmartWaypointMgr->GetPath(pathId);
        if (!path || path->empty())
            return;

        for (uint32 i = 1; i <= path->size(); ++i)
        {
            auto itr = path->find(i);
            if (itr == path->end())
                break;
            _path.emplace_back(itr->second->x, itr->second->y, itr->second->z);
        }

        me->GetMotionMaster()->Clear();
        me->SetWalk(!run);
        MoveToNextPoint();
    }

    void MoveToNextPoint()
    {
        if (_pathPoint >= _path.size())
            return;
        // the points are close together and follow the ground: the cave's navigation mesh only sends him astray
        me->GetMotionMaster()->MovePoint(_pathPoint + 1, _path[_pathPoint], false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || !_pathId || id != _pathPoint + 1)
            return;

        _pathPoint = id;
        OnPathPoint(_pathId, id);
        if (!_waitingForPlayer)
            MoveToNextPoint();
    }

    // the step is to follow him there: it was credited to anyone within 300 yards
    void ReachCenterWithPlayer()
    {
        _waitingForPlayer = false;
        Converse(6395, 100.0f);
        CreditPlayers(me, EVENT_FOLLOWED_TPAARTOS, 30.0f);
        MoveToNextPoint();
    }

    void OnPathPoint(uint32 pathId, uint32 point)
    {
        switch (pathId - PATH_BASE)
        {
            case 1:
                if (point == 1)
                    if (GameObject* ark = me->FindNearestGameObject(GO_ARK, 50.0f))
                        if (ark->AI())
                            ark->AI()->SetData(1, 1);
                break;
            case 2:
                if (point == 6)
                    Converse(6385, 100.0f);
                break;
            case 3:
                if (point == 9)
                    Say(SAY_FOUND_A_PLACE_TO_HIDE);
                break;
            case 5:
                if (point == 3)
                    Converse(6391, 50.0f);
                break;
            case 6:
                if (point == 2)
                    Converse(6392, 100.0f);
                break;
            case 7:
                if (point == 3)
                    me->SummonCreature(NPC_TERROR, TerrorPos, TEMPSUMMON_MANUAL_DESPAWN);
                break;
            case 9:
                if (point == 3)
                    Converse(6386, 100.0f);
                else if (point == 16)
                {
                    _waitingForPlayer = true;
                    if (me->FindNearestPlayer(30.0f))
                        ReachCenterWithPlayer();
                }
                else if (point == 18)
                    Say(SAY_DARK_OFFER_DOUBT);
                break;
            case 10:
                if (point == 4)
                    Converse(6396, 100.0f);
                break;
            case 17:
                if (point == 4)
                    Converse(6398, 100.0f);
                break;
            case 18:
                if (point == 1)
                    DoCast(me, SPELL_LIGHTFORGED, true);
                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_RESUME)
        {
            ResumeAt(uint8(value));
            return;
        }

        if (type != value)
            return;

        // far from the player, he may not have been updated yet: put back in place before going on
        if (!_resumed)
            ResumeAt(GetForgeStep(me->GetMap()));

        if (!_received.insert(type).second)
            return;

        Act(type);
    }

    void Act(uint32 data)
    {
        switch (data)
        {
            case 1:
                StartPath(PATH_FIRST, false);
                break;
            case 2:
                Quiet(5500);    // conversation 6383, started with this number by the event object
                Say(SAY_REMEMBERS_A_PLACE);
                StartPath(PATH_BASE + 0, true);
                break;
            case 3:
                Quiet(8000);    // conversation 6384, started 3 s after this number by the memory at the school
                Say(SAY_OTHER_CHILDREN);
                StartPath(PATH_BASE + 1, false);
                break;
            case 4:
                Converse(6092, 100.0f);
                StartPath(PATH_BASE + 2, true);
                break;
            case 5:
                StartPath(PATH_BASE + 3, true);
                break;
            case 6:
                StartPath(PATH_BASE + 4, true);
                break;
            case 7:
                StartPath(PATH_BASE + 5, true);
                break;
            case 8:
                Quiet(5000);    // conversation 6389, started with this number by the event object
                Say(SAY_WORTHY);
                _pathId = 0;
                if (Player* player = me->FindNearestPlayer(50.0f))
                    me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, float(PET_FOLLOW_ANGLE));
                break;
            case 9:
                StartPath(PATH_BASE + 7, true);
                break;
            case 10:
                StartPath(PATH_BASE + 8, false);
                _events.ScheduleEvent(EVENT_AFTER_TERROR_DIG, 5000);
                break;
            case 11:
                Say(SAY_DARKNESS_WILL_NOT);
                _events.ScheduleEvent(EVENT_AFTER_DARK_OFFER, 6000);
                break;
            case 12:
                StartPath(PATH_BASE + 11, true);
                break;
            case 13: case 14: case 15: case 16: case 17: case 18:
                Say(SAY_ASPECT_FIRST + (data - 13));
                _aspectsFreed.push_back(data);
                _events.ScheduleEvent(EVENT_AFTER_ASPECT, 3000);
                break;
            case 19:
                // cast with his last line, it left him in its held pose
                DoCast(me, SPELL_LIGHT_BURST, true);
                Talk(SAY_ENOUGH);
                _events.ScheduleEvent(EVENT_FALLEN_LIGHT, 6000);
                break;
            default:
                break;
        }
    }

    // a scenario resumes at its step, not on the way there
    void ResumeAt(uint8 step)
    {
        if (_resumed)
            return;
        _resumed = true;

        if (step == STEP_THE_CAVE || step > STEP_DEMISE)
            return;

        for (uint8 reached = 1; reached <= step; ++reached)
            for (uint32 data : DataDoneBefore[reached])
                if (data)
                    _received.insert(data);
        if (step == STEP_DEMISE)
            for (uint32 data = 16; data <= 18; ++data)
                _received.insert(data);

        _events.Reset();
        _aspectsFreed.clear();
        _pathId = 0;
        me->GetMotionMaster()->Clear();
        me->NearTeleportTo(ResumePos[step]);

        switch (step)
        {
            case STEP_THE_SERPENT:
                if (!me->FindNearestCreature(NPC_SWAMP_SERPENT, 200.0f))
                    me->SummonCreature(NPC_SWAMP_SERPENT, SerpentPos, TEMPSUMMON_MANUAL_DESPAWN);
                break;
            case STEP_SEARCH:
                Act(8);
                break;
            case STEP_FURY:
                // the crystal is gone by then (dug out): the Fury comes out where it stood
                if (!me->FindNearestCreature(NPC_CRYSTAL_FURY, 200.0f))
                    me->SummonCreature(NPC_CRYSTAL_FURY, CrystalPos, TEMPSUMMON_MANUAL_DESPAWN);
                break;
            case STEP_OUT_OF_SIGHT:
                if (!me->FindNearestCreature(NPC_TERROR, 200.0f))
                    me->SummonCreature(NPC_TERROR, TerrorPos, TEMPSUMMON_MANUAL_DESPAWN);
                break;
            case STEP_POSSIBILITIES:
                // the walk after the Terror is what credits this step
                Act(10);
                break;
            default:
                break;
        }
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_LIGHTS_JUDGMENT)
            return;

        me->SummonCreature(NPC_LIGHTFORGED_BEACON, BeaconPos, TEMPSUMMON_MANUAL_DESPAWN);
        if (Creature* fallen = me->FindNearestCreature(NPC_TPAARTOS_THE_FALLEN, 100.0f))
            if (fallen->AI())
                fallen->AI()->SetData(1, 1);
        CreditPlayers(me, EVENT_FINAL_BOSS, 100.0f);
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_waitingForPlayer)
        {
            if (_waitCheckTimer <= diff)
            {
                _waitCheckTimer = 1000;
                if (me->FindNearestPlayer(30.0f))
                    ReachCenterWithPlayer();
            }
            else
                _waitCheckTimer -= diff;
        }

        if (_quietMs)
        {
            _quietMs = diff >= _quietMs ? 0 : _quietMs - diff;
            if (!_quietMs && !_pendingLines.empty())
            {
                Talk(_pendingLines.front());
                _pendingLines.pop_front();
                if (!_pendingLines.empty())
                    Quiet(4000);
            }
        }

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_AFTER_TERROR_DIG:
                    DoCast(me, SPELL_TPAARTOS_DIG, true);
                    _events.ScheduleEvent(EVENT_AFTER_TERROR_OPEN, 5000);
                    break;
                case EVENT_AFTER_TERROR_OPEN:
                    if (GameObject* treasure = me->FindNearestGameObject(GO_TREASURE, 30.0f))
                    {
                        treasure->SetLootState(GO_READY);
                        treasure->UseDoorOrButton(0, false, me);
                    }
                    if (Creature* memory = me->FindNearestCreature(NPC_TPAARTOS_MEMORY, 100.0f))
                        if (memory->AI())
                            memory->AI()->SetData(3, 3);
                    _events.ScheduleEvent(EVENT_AFTER_TERROR_LEAVE, 5000);
                    break;
                case EVENT_AFTER_TERROR_LEAVE:
                    me->RemoveAllAuras();
                    StartPath(PATH_BASE + 9, true);
                    break;
                case EVENT_AFTER_DARK_OFFER:
                    StartPath(PATH_BASE + 10, true);
                    break;
                case EVENT_AFTER_ASPECT:
                    if (!_aspectsFreed.empty())
                    {
                        StartPath(PATH_BASE + _aspectsFreed.front() - 1, true);
                        _aspectsFreed.pop_front();
                    }
                    break;
                case EVENT_FALLEN_LIGHT:
                    Talk(SAY_LIGHT_WITH_TPAARTOS);
                    _events.ScheduleEvent(EVENT_FALLEN_LAST_PATH, 3000);
                    break;
                case EVENT_FALLEN_LAST_PATH:
                    StartPath(PATH_BASE + 18, false);
                    break;
                default:
                    break;
            }
        }
    }
};

// 128036 - Crystal
// nothing summoned the Crystal Fury, which credits the steps Search and Fury: the scenario stopped there
struct npc_forge_of_aeons_crystal : public ScriptedAI
{
    explicit npc_forge_of_aeons_crystal(Creature* creature) : ScriptedAI(creature) { }

    bool _freed = false;

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void OnSpellClick(Unit* clicker) override
    {
        if (_freed || !clicker)
            return;

        _freed = true;
        if (Creature* fury = me->SummonCreature(NPC_CRYSTAL_FURY, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
            if (fury->IsAIEnabled)
                fury->AI()->AttackStart(clicker);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_CRYSTAL_FREED && value == DATA_CRYSTAL_FREED)
            me->DespawnOrUnsummon();
    }
};

enum LightforgedBeacon
{
    QUEST_FORGE_OF_AEONS        = 49266,
    QUEST_FOR_THE_LIGHT         = 50071,
    QUEST_FOR_THE_ALLIANCE      = 49772     // a new Lightforged Draenei's first quest, from the Vindicaar to Stormwind
};

WorldLocation const ForgeEntrance(MAP_FORGE_OF_AEONS, 3390.96f, -755.794f, 36.1891f, 0.0f);
WorldLocation const StormwindEmbassy(0, -8187.721f, 782.624f, 72.562f, 0.726f);

// 130511 - Lightforged Beacon, on the Vindicaar
// it sent every click into the Forge, For the Light! included
struct npc_lightforged_beacon_vindicaar : public ScriptedAI
{
    explicit npc_lightforged_beacon_vindicaar(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker) override
    {
        Player* player = clicker ? clicker->ToPlayer() : nullptr;
        if (!player)
            return;

        QuestStatus const forTheAlliance = player->GetQuestStatus(QUEST_FOR_THE_ALLIANCE);
        if (player->GetQuestStatus(QUEST_FORGE_OF_AEONS) == QUEST_STATUS_INCOMPLETE)
            player->TeleportTo(ForgeEntrance);
        else if (forTheAlliance == QUEST_STATUS_INCOMPLETE || forTheAlliance == QUEST_STATUS_COMPLETE
            || player->GetQuestStatus(QUEST_FOR_THE_LIGHT) != QUEST_STATUS_NONE || player->GetQuestRewardStatus(QUEST_FORGE_OF_AEONS))
            player->TeleportTo(StormwindEmbassy);
    }
};

// map 1774
struct instance_forge_of_aeons : public InstanceScript
{
    explicit instance_forge_of_aeons(InstanceMap* map) : InstanceScript(map) { }

    WorldLocation _graveyard;
    // looked at once when loaded: during the scenario they despawn by themselves, only a resume finds them behind
    GuidUnorderedSet _justLoaded;
    // T'paartos is only updated near a player: the map puts him back in place as soon as he is loaded
    ObjectGuid _tpaartosToPlace;

    // the client's start safe location (6272) is outside the cave: a ghost comes back at the start of the scenario,
    // or at the forge's own safe location (6307) when it died nearer to it
    WorldLocation* GetClosestGraveYard(float x, float y, float z) override
    {
        Position const& spot = ScenarioStartPos.GetExactDistSq(x, y, z) <= ForgeSafeLoc.GetExactDistSq(x, y, z) ? ScenarioStartPos : ForgeSafeLoc;
        _graveyard.WorldRelocate(MAP_FORGE_OF_AEONS, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), spot.GetOrientation());
        return &_graveyard;
    }

    void OnCreatureCreate(Creature* creature) override
    {
        if (creature->GetEntry() == NPC_TPAARTOS_MEMORY || creature->GetEntry() == NPC_CRYSTAL)
            _justLoaded.insert(creature->GetGUID());
        else if (creature->GetEntry() == NPC_TPAARTOS)
            _tpaartosToPlace = creature->GetGUID();
    }

    // a memory that played its part, or the crystal once dug out, does not come back after a logout
    static uint8 StepItIsUsedIn(Creature const* creature)
    {
        if (creature->GetEntry() == NPC_CRYSTAL)
            return STEP_SEARCH;

        switch (creature->GetDBTableGUIDLow())
        {
            case 14207554: return STEP_EMPATHY;         // at the school
            case 14207552: return STEP_COMFORT;         // at the swamp
            case 14207508: return STEP_POSSIBILITIES;   // at the treasure
            default:       return STEP_DEMISE + 1;
        }
    }

    void Update(uint32 /*diff*/) override
    {
        uint8 const step = GetForgeStep(instance);

        if (!_tpaartosToPlace.IsEmpty())
        {
            if (Creature* tpaartos = instance->GetCreature(_tpaartosToPlace))
                if (tpaartos->IsInWorld())
                    if (auto ai = dynamic_cast<npc_forge_of_aeons_tpaartos*>(tpaartos->AI()))
                        ai->ResumeAt(step);
            _tpaartosToPlace.Clear();
        }

        if (_justLoaded.empty())
            return;
        for (ObjectGuid const& guid : _justLoaded)
            if (Creature* creature = instance->GetCreature(guid))
                if (step > StepItIsUsedIn(creature))
                    creature->DespawnOrUnsummon();
        _justLoaded.clear();
    }

    void onScenarionNextStep(uint32 newStep) override
    {
        // nothing moved him there: he crossed the hills in a straight line to the next path
        if (newStep == STEP_HIDDEN)
            if (Creature* tpaartos = FindCreatureNearPlayers(NPC_TPAARTOS))
                if (auto ai = dynamic_cast<npc_forge_of_aeons_tpaartos*>(tpaartos->AI()))
                    ai->StartPath(PATH_BASE + 6, true);
    }

    Creature* FindCreatureNearPlayers(uint32 entry)
    {
        Creature* found = nullptr;
        instance->ApplyOnEveryPlayer([&](Player* player)
        {
            if (!found)
                found = player->FindNearestCreature(entry, 500.0f);
        });
        return found;
    }
};

void AddSC_allied_race_lightforged_draenei()
{
    RegisterCreatureAI(npc_forge_of_aeons_tpaartos);
    RegisterCreatureAI(npc_forge_of_aeons_crystal);
    RegisterCreatureAI(npc_lightforged_beacon_vindicaar);
    RegisterInstanceScript(instance_forge_of_aeons, MAP_FORGE_OF_AEONS);
}
