////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
////////////////////////////////////////////

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "AreaTrigger.h"
#include "Conversation.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Scenario.h"
#include "ScenarioMgr.h"
#include "SmartScriptMgr.h"

enum VoidElfRecruitment
{
    QUEST_TELOGRUS_RIFT             = 48962,

    CONVERSATION_RANGER_ARRIVES     = 6468,
    CONVERSATION_RANGER_RIFT        = 6472,

    DISPLAY_SWIFT_WHITE_HAWKSTRIDER = 19483,
};

static void StartConversation(Player* player, uint32 conversationId)
{
    auto conversation = new Conversation;
    if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), conversationId, player, nullptr, player->GetPosition()))
        delete conversation;
}

// The High Elf Ranger who walks the Ghostlands with the player: a step behind on the left, at the player's pace,
// on a hawkstrider while the player rides
struct npc_ghostlands_high_elf_ranger : public ScriptedAI
{
    explicit npc_ghostlands_high_elf_ranger(Creature* creature) : ScriptedAI(creature) { }

    ObjectGuid _playerGuid;
    uint32 _checkTimer = 0;

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        _playerGuid = player->GetGUID();
        StartConversation(player, CONVERSATION_RANGER_ARRIVES);
        Follow(player);
    }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_TELOGRUS_RIFT)
            StartConversation(player, CONVERSATION_RANGER_RIFT);
    }

    void Follow(Player* player)
    {
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveFollow(player, 3.0f, float(M_PI * 3 / 4));
    }

    void MatchPlayer(Player* player)
    {
        bool const ride = player->IsMounted() && !me->isInCombat();
        if (ride && !me->IsMounted())
            me->Mount(DISPLAY_SWIFT_WHITE_HAWKSTRIDER);
        else if (!ride && me->IsMounted())
            me->Dismount();

        if (me->IsWalking() != player->IsWalking())
            me->SetWalk(player->IsWalking());

        for (UnitMoveType moveType : { MOVE_WALK, MOVE_RUN, MOVE_SWIM })
            if (me->GetSpeedRate(moveType) != player->GetSpeedRate(moveType))
                me->SetSpeed(moveType, player->GetSpeedRate(moveType));
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
        {
            if (me->IsMounted())
                me->Dismount();
            DoMeleeAttackIfReady();
            return;
        }

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 250;

        Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
        if (!player)
            return;

        MatchPlayer(player);

        // back on the player's heels after a fight or a teleport
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
            Follow(player);
    }
};

// Telogrus Rift (scenario 1410, map 1622)
enum TelogrusRift
{
    MAP_TELOGRUS_RIFT           = 1622,

    STEP_SPEAK_WITH_UMBRIC      = 0,
    STEP_WALK_IN_SHADOW         = 1,
    STEP_REVELATIONS            = 2,
    STEP_THE_VOID               = 3,
    STEP_THE_RIFT               = 4,
    STEP_A_FORCE_APPROACHES     = 5,
    STEP_NHRGHESH               = 6,
    STEP_FORGE_OF_DURZAAN       = 7,
    STEP_POWER_OF_THE_VOIDFORGE = 8,
    STEP_STOP_TRANSFORMATION    = 9,

    NPC_UMBRIC                  = 126646,
    NPC_ALLERIA                 = 126602,
    NPC_DURZAAN                 = 126470,
    NPC_PUZZLE_BOX              = 126354,
    NPC_VOID_MAGE               = 126630,
    NPC_VOID_WARLOCK            = 126639,
    NPC_VOID_PORTAL             = 127018,
    NPC_CREEPING_VOID           = 126489,
    NPC_NETHERGUARD_ADEPT       = 126492,

    // the three Alleria of the map, one per island she waits on
    GUID_ALLERIA_ENTRANCE       = 14207888,
    GUID_ALLERIA_SECOND_ISLAND  = 14207924,

    GOSSIP_MENU_UMBRIC          = 21491,

    EVENT_SPOKE_WITH_UMBRIC     = 60172,
    EVENT_WALKED_IN_SHADOW      = 59980,
    EVENT_NETHER_PRINCE_DEAD    = 59982,
    // sent by the void rifts' spells: the criteria trees of these two steps are missing from the client's data
    EVENT_FIRST_RIFT_TAKEN      = 60587,
    EVENT_SECOND_RIFT_TAKEN     = 60588,

    CONVERSATION_UMBRIC_MEETS   = 6654,
    CONVERSATION_THE_VORTEX     = 6338,
    CONVERSATION_THE_FORGES     = 6648,
    CONVERSATION_DURZAAN_ENGAGE = 6651,

    SPELL_VOIDFORM              = 250844,
    SPELL_NEGATION_BLADE        = 252695,

    AREATRIGGER_UMBRIC          = 16086,

    PATH_UMBRIC                 = 126646,
    PATH_ALLERIA_WALK           = 126602,
    PATH_ALLERIA_TO_PORTAL      = 12660200,
    PATH_ALLERIA_SECOND_ISLAND  = 12660201,
    PATH_ALLERIA_THIRD_ISLAND   = 12660202,

    SAY_ALLERIA_OVER_HERE       = 0,
    SAY_DURZAAN_DEATH           = 2,

    // Umbric's walk once spoken to
    EVENT_UMBRIC_WALK           = 1,
    EVENT_ALLERIA_WALK,
    EVENT_WALK_CREDIT,
    EVENT_PUZZLE_BOX,
    EVENT_VOIDFORM,
    EVENT_ALLERIA_TO_PORTAL,
    EVENT_NEGATION_BLADE,

    ACTION_RESUME               = 1,
};

Position const UmbricAreaTriggers[] =
{
    { 1372.0f, 2900.0f, 58.0f }, { 1582.0f, 3063.0f, 28.0f }, { 1628.0f, 3078.0f, 28.0f }, { 1568.0f, 3015.0f, 23.0f },
    { 1879.0f, 3292.0f, 98.0f }, { 1877.0f, 3327.0f, 99.0f }, { 2047.0f, 3327.0f, 61.0f }, { 2063.0f, 3369.0f, 64.0f },
    { 2115.0f, 3348.0f, 60.0f }, { 2134.0f, 3301.0f, 58.0f }, { 2056.0f, 3300.0f, 61.0f }, { 2088.0f, 3332.0f, 60.0f },
};
Position const CreepingVoidAmbush = { 1353.64f, 2837.96f, 63.198f, 0.0f };
Position const NetherguardAdeptAmbush = { 1383.29f, 2850.84f, 59.001f, 0.0f };
Position const DurzaanLanding = { 2111.0f, 3335.26f, 56.1649f, 0.0f };

static uint8 GetTelogrusStep(Map const* map)
{
    if (Scenario* scenario = sScenarioMgr->GetScenario(map->GetInstanceId()))
        return uint8(scenario->GetCurrentStep());
    return STEP_SPEAK_WITH_UMBRIC;
}

static void ConverseWithPlayersAround(WorldObject* source, uint32 conversationId, float range)
{
    std::list<Player*> players;
    source->GetPlayerListInGrid(players, range);
    for (Player* player : players)
        StartConversation(player, conversationId);
}

static void CreditPlayersAround(WorldObject* source, uint32 eventId, float range)
{
    std::list<Player*> players;
    source->GetPlayerListInGrid(players, range);
    for (Player* player : players)
        player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, eventId, 0, 0, nullptr, true);
}

static std::vector<Position> LoadSmartPath(uint32 pathId)
{
    std::vector<Position> points;
    if (WPPath* path = sSmartWaypointMgr->GetPath(pathId))
        for (uint32 i = 1; i <= path->size(); ++i)
        {
            auto itr = path->find(i);
            if (itr == path->end())
                break;
            points.emplace_back(itr->second->x, itr->second->y, itr->second->z);
        }
    return points;
}

// walks a waypoint path of the database point by point and reports each point reached
struct PathWalker
{
    std::vector<Position> Points;
    uint32 PathId = 0;
    uint32 Reached = 0;

    void Start(Creature* me, uint32 pathId, bool run)
    {
        Points = LoadSmartPath(pathId);
        PathId = pathId;
        Reached = 0;
        me->GetMotionMaster()->Clear();
        me->SetWalk(!run);
        Next(me);
    }

    void Next(Creature* me)
    {
        if (Reached < Points.size())
            me->GetMotionMaster()->MovePoint(Reached + 1, Points[Reached]);
    }

    // the point reached, 0 when the movement is not one of the path's
    uint32 OnMovementInform(Creature* me, uint32 type, uint32 id)
    {
        if (type != POINT_MOTION_TYPE || !PathId || id != Reached + 1)
            return 0;
        Reached = id;
        Next(me);
        return id;
    }

    // straight to where the path ends, for a scenario resumed past it
    static void PlaceAtEnd(Creature* me, uint32 pathId)
    {
        std::vector<Position> points = LoadSmartPath(pathId);
        if (points.empty())
            return;
        Position const& end = points.back();
        float const facing = points.size() > 1 ? points[points.size() - 2].GetAngle(&end) : me->GetOrientation();
        me->GetMotionMaster()->Clear();
        me->NearTeleportTo(end.GetPositionX(), end.GetPositionY(), end.GetPositionZ(), facing);
        me->SetHomePosition(end.GetPositionX(), end.GetPositionY(), end.GetPositionZ(), facing);
    }
};

// 126646 - Magister Umbric, at the entrance: spoken to, he walks with Alleria to the puzzle box and takes his voidform
struct npc_telogrus_umbric : public ScriptedAI
{
    explicit npc_telogrus_umbric(Creature* creature) : ScriptedAI(creature) { }

    EventMap _events;
    PathWalker _walk;
    bool _triggersPlaced = false;
    bool _started = false;

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void PlaceAreaTriggers()
    {
        _triggersPlaced = true;
        for (Position const& pos : UmbricAreaTriggers)
        {
            auto areaTrigger = new AreaTrigger;
            if (!areaTrigger->CreateAreaTrigger(sObjectMgr->GetGenerator<HighGuid::AreaTrigger>()->Generate(), 0, me, nullptr, pos, pos, nullptr, ObjectGuid::Empty, AREATRIGGER_UMBRIC))
                delete areaTrigger;
        }
    }

    void sGossipSelect(Player* player, uint32 menuId, uint32 /*gossipListId*/) override
    {
        if (menuId != GOSSIP_MENU_UMBRIC || _started)
            return;

        player->PlayerTalkClass->SendCloseGossip();
        StartConversation(player, CONVERSATION_UMBRIC_MEETS);
        player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, EVENT_SPOKE_WITH_UMBRIC, 0, 0, nullptr, true);
        me->SetFacingToObject(player);
        StartWalk(8000);
    }

    void StartWalk(uint32 delay)
    {
        _started = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        _events.Reset();
        _events.ScheduleEvent(EVENT_UMBRIC_WALK, delay);
        _events.ScheduleEvent(EVENT_ALLERIA_WALK, delay + 2000);
        _events.ScheduleEvent(EVENT_WALK_CREDIT, delay + 52000);
        _events.ScheduleEvent(EVENT_PUZZLE_BOX, delay + 54000);
        _events.ScheduleEvent(EVENT_VOIDFORM, delay + 55500);
        _events.ScheduleEvent(EVENT_ALLERIA_TO_PORTAL, delay + 60500);
    }

    // a scenario resumed: the walk starts over if it was not over, else he waits at its end in his voidform
    void ResumeAt(uint8 step)
    {
        if (step == STEP_WALK_IN_SHADOW)
            StartWalk(2000);
        else if (step > STEP_WALK_IN_SHADOW)
        {
            _started = true;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            PathWalker::PlaceAtEnd(me, PATH_UMBRIC);
            DoCast(me, SPELL_VOIDFORM, true);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        _walk.OnMovementInform(me, type, id);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_triggersPlaced)
            PlaceAreaTriggers();

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_UMBRIC_WALK:
                    _walk.Start(me, PATH_UMBRIC, false);
                    break;
                case EVENT_ALLERIA_WALK:
                    if (Creature* alleria = me->FindNearestCreature(NPC_ALLERIA, 100.0f))
                        alleria->AI()->SetData(1, 1);
                    break;
                case EVENT_WALK_CREDIT:
                    // to the whole map: a player resumed at this step may have logged out away from the walk
                    me->GetMap()->ApplyOnEveryPlayer([](Player* player)
                    {
                        player->UpdateAchievementCriteria(CRITERIA_TYPE_SCRIPT_EVENT_2, EVENT_WALKED_IN_SHADOW, 0, 0, nullptr, true);
                    });
                    break;
                case EVENT_PUZZLE_BOX:
                    if (Creature* box = me->FindNearestCreature(NPC_PUZZLE_BOX, 100.0f))
                        box->AI()->SetData(1, 1);
                    break;
                case EVENT_VOIDFORM:
                {
                    DoCast(me, SPELL_VOIDFORM);
                    std::list<Creature*> casters;
                    me->GetCreatureListWithEntryInGrid(casters, NPC_VOID_MAGE, 30.0f);
                    me->GetCreatureListWithEntryInGrid(casters, NPC_VOID_WARLOCK, 30.0f);
                    for (Creature* caster : casters)
                        caster->AI()->SetData(1, 1);
                    me->SummonCreature(NPC_CREEPING_VOID, CreepingVoidAmbush, TEMPSUMMON_MANUAL_DESPAWN);
                    me->SummonCreature(NPC_NETHERGUARD_ADEPT, NetherguardAdeptAmbush, TEMPSUMMON_MANUAL_DESPAWN);
                    break;
                }
                case EVENT_ALLERIA_TO_PORTAL:
                    if (Creature* alleria = me->FindNearestCreature(NPC_ALLERIA, 100.0f))
                        alleria->AI()->SetData(2, 2);
                    break;
                default:
                    break;
            }
        }
    }
};

// 126602 - Alleria Windrunner: she walks with Umbric, opens the portal at the entrance, then leads across the islands
struct npc_telogrus_alleria : public ScriptedAI
{
    explicit npc_telogrus_alleria(Creature* creature) : ScriptedAI(creature) { }

    PathWalker _walk;
    std::set<uint32> _received;

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void SetData(uint32 id, uint32 /*value*/) override
    {
        // each order is carried out once: an event object or a resume may send it again
        if (!_received.insert(id).second)
            return;

        switch (id)
        {
            case 1:
                _walk.Start(me, PATH_ALLERIA_WALK, false);
                break;
            case 2:
                _walk.Start(me, PATH_ALLERIA_TO_PORTAL, true);
                break;
            case 3:
                _walk.Start(me, PATH_ALLERIA_SECOND_ISLAND, true);
                break;
            case 4:
            {
                // the order is sent to the nearest Alleria: the one who led across the second island takes it
                if (me->GetDBTableGUIDLow() != GUID_ALLERIA_SECOND_ISLAND)
                {
                    _received.erase(id);
                    if (InstanceScript* instance = me->GetInstanceScript())
                        if (Creature* leader = instance->instance->GetCreature(instance->GetGuidData(GUID_ALLERIA_SECOND_ISLAND)))
                            leader->AI()->SetData(4, 4);
                    return;
                }
                // the third island is across the void: she steps through to where her path starts
                std::vector<Position> points = LoadSmartPath(PATH_ALLERIA_THIRD_ISLAND);
                if (!points.empty())
                    me->NearTeleportTo(points.front().GetPositionX(), points.front().GetPositionY(), points.front().GetPositionZ(), me->GetOrientation());
                _walk.Start(me, PATH_ALLERIA_THIRD_ISLAND, true);
                break;
            }
            default:
                break;
        }
    }

    void ResumeAt(uint8 step)
    {
        switch (me->GetDBTableGUIDLow())
        {
            case GUID_ALLERIA_ENTRANCE:
                if (step >= STEP_REVELATIONS)
                {
                    _received.insert(1);
                    _received.insert(2);
                    PathWalker::PlaceAtEnd(me, PATH_ALLERIA_TO_PORTAL);
                    // the portal she opened is not saved: it is opened again while it is still to be taken
                    if (step == STEP_REVELATIONS && !me->FindNearestCreature(NPC_VOID_PORTAL, 30.0f))
                        SummonPortal();
                }
                break;
            case GUID_ALLERIA_SECOND_ISLAND:
                if (step == STEP_THE_VOID)
                    SetData(3, 3);
                else if (step == STEP_THE_RIFT)
                {
                    _received.insert(3);
                    PathWalker::PlaceAtEnd(me, PATH_ALLERIA_SECOND_ISLAND);
                }
                else if (step == STEP_A_FORCE_APPROACHES)
                {
                    _received.insert(3);
                    SetData(4, 4);
                }
                else if (step > STEP_A_FORCE_APPROACHES)
                {
                    _received.insert(3);
                    _received.insert(4);
                    PathWalker::PlaceAtEnd(me, PATH_ALLERIA_THIRD_ISLAND);
                }
                break;
            default:
                break;
        }
    }

    void SummonPortal()
    {
        me->SummonCreature(NPC_VOID_PORTAL, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        uint32 const point = _walk.OnMovementInform(me, type, id);
        if (!point || _walk.PathId != PATH_ALLERIA_TO_PORTAL)
            return;

        if (point == 3)
            Talk(SAY_ALLERIA_OVER_HERE);
        else if (point == _walk.Points.size())
            SummonPortal();
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 126470 - Nether-Prince Durzaan: above his forges until they are shut down, then he comes down to fight
struct npc_telogrus_durzaan : public ScriptedAI
{
    explicit npc_telogrus_durzaan(Creature* creature) : ScriptedAI(creature) { }

    EventMap _events;
    bool _landed = false;

    void Reset() override
    {
        _events.Reset();
        if (!_landed)
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetDisableGravity(true);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        }
    }

    void ResumeAt(uint8 step)
    {
        if (step >= STEP_STOP_TRANSFORMATION)
            Land();
    }

    void Land()
    {
        if (_landed)
            return;
        _landed = true;
        me->GetMotionMaster()->MovePoint(1, DurzaanLanding, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 1)
            return;

        me->SetDisableGravity(false);
        me->SetHomePosition(DurzaanLanding);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        ConverseWithPlayersAround(me, CONVERSATION_DURZAAN_ENGAGE, 100.0f);
        _events.ScheduleEvent(EVENT_NEGATION_BLADE, urand(3000, 8000));
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DURZAAN_DEATH);
        CreditPlayersAround(me, EVENT_NETHER_PRINCE_DEAD, 100.0f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_NEGATION_BLADE)
        {
            DoCastVictim(SPELL_NEGATION_BLADE);
            _events.ScheduleEvent(EVENT_NEGATION_BLADE, urand(4000, 8000));
        }

        DoMeleeAttackIfReady();
    }
};

// map 1622
struct instance_telogrus_rift : public InstanceScript
{
    explicit instance_telogrus_rift(InstanceMap* map) : InstanceScript(map) { }

    // each creature of the story is set as the step reached asks as soon as it is in the world (a resumed scenario)
    std::vector<ObjectGuid> _toPlace;
    ObjectGuid _alleriaSecondIsland;
    ObjectGuid _durzaan;
    Position _umbricEnd;

    void Initialize() override
    {
        std::vector<Position> walk = LoadSmartPath(PATH_UMBRIC);
        if (!walk.empty())
            _umbricEnd = walk.back();
    }

    void OnCreatureCreate(Creature* creature) override
    {
        switch (creature->GetEntry())
        {
            case NPC_ALLERIA:
                if (creature->GetDBTableGUIDLow() == GUID_ALLERIA_SECOND_ISLAND)
                    _alleriaSecondIsland = creature->GetGUID();
                _toPlace.push_back(creature->GetGUID());
                break;
            case NPC_DURZAAN:
                _durzaan = creature->GetGUID();
                _toPlace.push_back(creature->GetGUID());
                break;
            case NPC_UMBRIC:
            case NPC_PUZZLE_BOX:
            case NPC_VOID_MAGE:
            case NPC_VOID_WARLOCK:
                _toPlace.push_back(creature->GetGUID());
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGuidData(uint32 type) const override
    {
        if (type == GUID_ALLERIA_SECOND_ISLAND)
            return _alleriaSecondIsland;
        return ObjectGuid::Empty;
    }

    void Update(uint32 /*diff*/) override
    {
        if (_toPlace.empty())
            return;

        uint8 const step = GetTelogrusStep(instance);
        for (auto itr = _toPlace.begin(); itr != _toPlace.end();)
        {
            Creature* creature = instance->GetCreature(*itr);
            if (creature && !creature->IsInWorld())
            {
                ++itr;
                continue;
            }
            if (creature)
                Place(creature, step);
            itr = _toPlace.erase(itr);
        }
    }

    void Place(Creature* creature, uint8 step)
    {
        switch (creature->GetEntry())
        {
            case NPC_UMBRIC:
                if (auto ai = dynamic_cast<npc_telogrus_umbric*>(creature->AI()))
                    ai->ResumeAt(step);
                break;
            case NPC_ALLERIA:
                if (auto ai = dynamic_cast<npc_telogrus_alleria*>(creature->AI()))
                    ai->ResumeAt(step);
                break;
            case NPC_DURZAAN:
                if (auto ai = dynamic_cast<npc_telogrus_durzaan*>(creature->AI()))
                    ai->ResumeAt(step);
                break;
            case NPC_PUZZLE_BOX:
                if (step > STEP_WALK_IN_SHADOW)
                    creature->AI()->SetData(1, 1);
                break;
            case NPC_VOID_MAGE:
            case NPC_VOID_WARLOCK:
                // those around the puzzle box took their voidform with Umbric
                if (step > STEP_WALK_IN_SHADOW && creature->GetExactDist2d(&_umbricEnd) <= 30.0f)
                    creature->AI()->SetData(1, 1);
                break;
            default:
                break;
        }
    }

    void onScenarionNextStep(uint32 newStep) override
    {
        switch (newStep)
        {
            case STEP_THE_RIFT:
                ConverseWithEveryPlayer(CONVERSATION_THE_VORTEX);
                break;
            case STEP_FORGE_OF_DURZAAN:
                ConverseWithEveryPlayer(CONVERSATION_THE_FORGES);
                break;
            case STEP_STOP_TRANSFORMATION:
                if (Creature* durzaan = instance->GetCreature(_durzaan))
                    if (auto ai = dynamic_cast<npc_telogrus_durzaan*>(durzaan->AI()))
                        ai->Land();
                break;
            default:
                break;
        }
    }

    // the two "use the void portal" steps have no criteria tree in the client's data: taking the rift ends them
    void ProcessEvent(WorldObject* /*obj*/, uint32 eventId) override
    {
        Scenario* scenario = sScenarioMgr->GetScenario(instance->GetInstanceId());
        if (!scenario)
            return;

        uint32 const step = scenario->GetCurrentStep();
        if ((eventId == EVENT_FIRST_RIFT_TAKEN && step == STEP_THE_RIFT) || (eventId == EVENT_SECOND_RIFT_TAKEN && step == STEP_FORGE_OF_DURZAAN))
            scenario->SetCurrentStep(uint8(step + 1));
    }

    void ConverseWithEveryPlayer(uint32 conversationId)
    {
        instance->ApplyOnEveryPlayer([conversationId](Player* player) { StartConversation(player, conversationId); });
    }
};

enum RiftTraffic
{
    NPC_HIGH_ELF_WAYFARER   = 132671,
};

// a way taken by the wayfarers: where they appear, the points they pass, where they are gone
typedef std::vector<Position> WayfarerLane;

// Stormwind embassy, rift to Telogrus (279608): from the rift to the cabin west of the embassy (between the lampposts, then
// through its door), round the fence to the road towards the city gate, and east towards the lake; each way is walked in or out
WayfarerLane const StormwindLanes[] =
{
    { { -8173.6f, 776.4f, 74.56f }, { -8178.5f, 778.0f, 73.96f }, { -8183.0f, 781.2f, 73.29f },
      { -8187.4f, 783.0f, 72.81f }, { -8191.6f, 782.6f, 72.66f }, { -8195.4f, 782.2f, 72.64f },
      { -8199.0f, 783.5f, 72.56f }, { -8201.4f, 788.4f, 72.56f }, { -8202.3f, 793.9f, 71.66f },
      { -8201.5f, 799.0f, 71.73f }, { -8200.5f, 804.2f, 71.05f }, { -8199.2f, 809.5f, 70.85f },
      { -8197.7f, 814.3f, 70.92f }, { -8195.0f, 818.9f, 70.67f }, { -8192.0f, 823.2f, 70.46f },
      { -8189.7f, 828.2f, 70.41f }, { -8186.6f, 832.4f, 70.66f }, { -8184.3f, 837.5f, 70.99f },
      { -8181.4f, 841.8f, 70.81f }, { -8178.5f, 846.0f, 70.71f }, { -8177.5f, 851.0f, 70.87f },
      { -8179.3f, 856.3f, 70.34f }, { -8181.0f, 857.8f, 70.56f }, { -8182.6f, 859.6f, 70.47f },
      { -8184.6f, 860.8f, 70.59f } },
    { { -8173.6f, 776.4f, 74.56f }, { -8178.0f, 773.0f, 72.66f }, { -8182.0f, 769.4f, 72.58f },
      { -8186.5f, 769.6f, 72.58f }, { -8191.0f, 771.0f, 72.58f }, { -8195.6f, 770.3f, 72.83f },
      { -8200.3f, 769.6f, 73.25f }, { -8204.3f, 765.6f, 73.80f }, { -8207.8f, 761.9f, 74.58f },
      { -8212.6f, 759.4f, 73.77f }, { -8216.8f, 756.3f, 73.72f }, { -8220.3f, 752.2f, 74.48f },
      { -8223.1f, 747.0f, 74.53f }, { -8227.0f, 743.6f, 74.45f }, { -8231.0f, 740.3f, 74.49f },
      { -8234.6f, 736.8f, 74.19f }, { -8237.9f, 732.4f, 76.63f }, { -8240.9f, 728.3f, 76.06f },
      { -8244.1f, 724.4f, 76.33f }, { -8247.7f, 720.9f, 77.28f }, { -8250.1f, 715.7f, 78.01f },
      { -8253.5f, 711.8f, 78.48f }, { -8257.4f, 708.2f, 79.17f }, { -8261.6f, 705.3f, 80.05f },
      { -8265.8f, 702.4f, 81.28f }, { -8269.8f, 698.9f, 82.91f }, { -8274.3f, 696.1f, 84.45f },
      { -8278.6f, 693.1f, 84.60f }, { -8282.5f, 689.8f, 85.33f }, { -8286.4f, 686.4f, 86.32f },
      { -8289.7f, 682.4f, 87.40f }, { -8293.8f, 679.0f, 87.48f } },
    { { -8173.6f, 776.4f, 74.56f }, { -8174.4f, 771.1f, 72.68f }, { -8175.3f, 765.7f, 72.51f },
      { -8174.1f, 760.5f, 72.45f }, { -8168.2f, 757.0f, 72.07f }, { -8164.0f, 754.1f, 71.45f },
      { -8160.7f, 750.0f, 70.95f }, { -8156.4f, 746.9f, 70.32f }, { -8152.2f, 743.9f, 69.91f },
      { -8148.7f, 740.0f, 69.70f }, { -8144.8f, 736.6f, 69.52f }, { -8139.8f, 734.3f, 69.16f },
      { -8138.7f, 732.7f, 69.15f } },
};

// Telogrus Rift, rift to Stormwind (279607): both ways follow the pale track across the island, side by side, those bound
// for Stormwind coming from the rift at the edge of the abyss, those from Stormwind going to it
WayfarerLane const TelogrusLanes[] =
{
    { { 2044.4f, 3333.4f, 58.31f }, { 2044.9f, 3335.0f, 58.33f }, { 2050.7f, 3337.3f, 58.25f },
      { 2056.7f, 3338.8f, 57.96f }, { 2062.4f, 3336.9f, 57.91f }, { 2067.9f, 3334.1f, 57.90f },
      { 2072.6f, 3330.2f, 57.39f }, { 2077.8f, 3326.6f, 56.83f }, { 2083.0f, 3323.5f, 56.25f },
      { 2088.7f, 3321.0f, 55.61f }, { 2094.9f, 3320.5f, 55.13f }, { 2100.9f, 3320.5f, 54.75f },
      { 2106.9f, 3320.8f, 54.78f }, { 2112.9f, 3321.4f, 54.87f }, { 2118.9f, 3323.1f, 54.81f },
      { 2124.9f, 3323.1f, 54.70f }, { 2131.1f, 3322.1f, 54.73f }, { 2137.1f, 3323.1f, 55.02f },
      { 2142.3f, 3326.3f, 54.95f }, { 2149.7f, 3331.4f, 54.98f } },
    { { 2148.2f, 3331.4f, 54.96f }, { 2145.2f, 3323.4f, 54.86f }, { 2142.9f, 3317.1f, 54.88f },
      { 2138.4f, 3313.1f, 54.77f }, { 2132.4f, 3311.9f, 54.73f }, { 2126.2f, 3311.7f, 54.75f },
      { 2120.2f, 3312.2f, 54.71f }, { 2114.2f, 3312.7f, 54.71f }, { 2108.5f, 3315.1f, 54.71f },
      { 2102.5f, 3316.9f, 54.72f }, { 2096.5f, 3316.1f, 54.96f }, { 2090.5f, 3315.8f, 55.36f },
      { 2084.5f, 3317.4f, 55.84f }, { 2078.8f, 3320.0f, 56.26f }, { 2074.9f, 3324.6f, 56.71f },
      { 2070.2f, 3328.7f, 57.31f }, { 2066.0f, 3333.3f, 57.90f }, { 2060.1f, 3335.1f, 58.10f },
      { 2054.1f, 3334.6f, 58.29f }, { 2048.1f, 3333.3f, 58.34f }, { 2044.4f, 3333.4f, 58.31f } },
};

// a rift between Stormwind and Telogrus: high elf wayfarers come out of it and others walk into it, as long as someone
// sees it; a way takes one wayfarer at a time, the next one waits until he is gone, so that none meet on it
struct go_rift_wayfarers : public GameObjectAI
{
    go_rift_wayfarers(GameObject* go, WayfarerLane const* lanes, size_t laneCount, bool bothWays) : GameObjectAI(go),
        _lanes(lanes), _laneCount(laneCount), _bothWays(bothWays), _walkers(laneCount)
    {
        // each way has its own clock, started apart: the wayfarers never come all at once
        for (size_t i = 0; i < laneCount; ++i)
            _timers.push_back(urand(3000, 20000) + uint32(i) * 6000);
    }

    struct Walker
    {
        ObjectGuid Guid;
        Position End;
        uint32 StillMs = 0;
    };

    WayfarerLane const* _lanes;
    size_t _laneCount;
    bool _bothWays;
    std::vector<uint32> _timers;
    std::vector<Walker> _walkers;

    bool SomeoneSeesIt() const
    {
        std::list<Player*> players;
        go->GetPlayerListInGrid(players, 150.0f);
        for (Player* player : players)
            if (player->InSamePhase(go))
                return true;
        return false;
    }

    // the wayfarer of this way is gone: through the rift, at the end of the way, or stopped short of it
    bool WalkOver(Walker& walker, uint32 diff)
    {
        Creature* wayfarer = go->GetMap()->GetCreature(walker.Guid);
        if (!wayfarer || !wayfarer->IsAlive())
            return true;

        bool over = wayfarer->GetExactDist2d(&walker.End) < 2.5f;
        if (!over && !wayfarer->isMoving())
            over = (walker.StillMs += diff) > 3000;
        if (over)
            wayfarer->DespawnOrUnsummon();
        return over;
    }

    void UpdateAI(uint32 diff) override
    {
        for (size_t i = 0; i < _laneCount; ++i)
        {
            Walker& walker = _walkers[i];
            if (!walker.Guid.IsEmpty())
            {
                if (!WalkOver(walker, diff))
                    continue;
                walker.Guid.Clear();
                _timers[i] = urand(25000, 40000);
            }

            if (_timers[i] > diff)
            {
                _timers[i] -= diff;
                continue;
            }
            _timers[i] = urand(25000, 40000);
            if (SomeoneSeesIt())
                SendWayfarer(i);
        }
    }

    void SendWayfarer(size_t laneIndex)
    {
        WayfarerLane lane = _lanes[laneIndex];
        if (_bothWays && urand(0, 1))
            std::reverse(lane.begin(), lane.end());

        TempSummon* wayfarer = go->SummonCreature(NPC_HIGH_ELF_WAYFARER, lane.front(), TEMPSUMMON_TIMED_DESPAWN, 120 * IN_MILLISECONDS);
        if (!wayfarer)
            return;

        // only those who see the rift see who comes and goes through it
        wayfarer->SetPhaseId(go->GetPhases(), true);
        wayfarer->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        wayfarer->SetReactState(REACT_PASSIVE);

        // one smooth run through every point of the way, no stop on it
        std::vector<G3D::Vector3> points;
        for (Position const& point : lane)
            points.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
        wayfarer->GetMotionMaster()->MoveSmoothPath(1, points.data(), points.size(), false);

        Walker& walker = _walkers[laneIndex];
        walker.Guid = wayfarer->GetGUID();
        walker.End = lane.back();
        walker.StillMs = 0;
    }
};

// 279608 - Rift in Telogrus, at the Stormwind embassy
struct go_stormwind_rift_to_telogrus : public go_rift_wayfarers
{
    explicit go_stormwind_rift_to_telogrus(GameObject* go) : go_rift_wayfarers(go, StormwindLanes, std::size(StormwindLanes), true) { }
};

// 279607 - The rift in Stormwind, at Telogrus Rift
struct go_telogrus_rift_to_stormwind : public go_rift_wayfarers
{
    explicit go_telogrus_rift_to_stormwind(GameObject* go) : go_rift_wayfarers(go, TelogrusLanes, std::size(TelogrusLanes), false) { }
};

void AddSC_allied_race_void_elf()
{
    RegisterCreatureAI(npc_ghostlands_high_elf_ranger);
    RegisterGameObjectAI(go_stormwind_rift_to_telogrus);
    RegisterGameObjectAI(go_telogrus_rift_to_stormwind);
    RegisterCreatureAI(npc_telogrus_umbric);
    RegisterCreatureAI(npc_telogrus_alleria);
    RegisterCreatureAI(npc_telogrus_durzaan);
    RegisterInstanceScript(instance_telogrus_rift, MAP_TELOGRUS_RIFT);
}
