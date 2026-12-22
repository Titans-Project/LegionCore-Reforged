// Portions Copyright (C) 2026 DjusikW <https://github.com/DjusikW>
////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
////////////////////////////////////////////

#include "Unit.h"
#include "GameObjectAI.h"
#include "gilneas.h"
#include "ScriptedEscortAI.h"
#include "Vehicle.h"
#include "CharmInfo.h"
#include "CombatAI.h"
#include "DB2Stores.h"
#include "MoveSplineInit.h"
#include "PassiveAI.h"
#include "SmartScriptMgr.h"
#include "TaskScheduler.h"
#include "QuestData.h"

//Phase 1
/*######
## npc_prince_liam_greymane_phase1
######*/

class npc_prince_liam_greymane_phase1 : public CreatureScript
{
public:
    npc_prince_liam_greymane_phase1() : CreatureScript("npc_prince_liam_greymane_phase1") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_prince_liam_greymane_phase1AI (creature);
    }

    struct npc_prince_liam_greymane_phase1AI : public ScriptedAI
    {
        npc_prince_liam_greymane_phase1AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSay = 0;    // time left before the next line, 0 when no speech is running
        uint8 cSay = 0;     // next line
        GuidSet heard;      // players who already heard the speech: it is not given to them again

        void Reset() override
        {
            tSay = 0;
            cSay = 0;
        }

        void MoveInLineOfSight(Unit* who) override
        {
            ScriptedAI::MoveInLineOfSight(who);

            if (tSay || !who || who->GetTypeId() != TYPEID_PLAYER || heard.count(who->GetGUID()) || !me->IsWithinDistInMap(who, 30.0f))
                return;

            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 30.0f);
            for (Player* player : players)
                heard.insert(player->GetGUID());
            heard.insert(who->GetGUID());

            cSay = 0;
            tSay = 1;
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->getVictim() || !tSay)
                return;

            if (tSay > diff)
            {
                tSay -= diff;
                return;
            }

            static uint8 const lines[] = { SAY_PRINCE_LIAM_GREYMANE_1, SAY_PRINCE_LIAM_GREYMANE_2, SAY_PRINCE_LIAM_GREYMANE_3 };
            Talk(lines[cSay]);
            tSay = ++cSay < 3 ? uint32(DELAY_SAY_PRINCE_LIAM_GREYMANE) : 0;
        }
    };
};

/*######
## npc_gilneas_city_guard_phase1
######*/

// the guard who faces the Panicked Citizens is the only one who talks
uint64 const GUID_GUARD_AT_CITY_GATE = 149767;

class npc_gilneas_city_guard_phase1 : public CreatureScript
{
public:
    npc_gilneas_city_guard_phase1() : CreatureScript("npc_gilneas_city_guard_phase1") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_gilneas_city_guard_phase1AI (creature);
    }

    struct npc_gilneas_city_guard_phase1AI : public ScriptedAI
    {
        npc_gilneas_city_guard_phase1AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSay = 0; //Time left for say

        //Evade or Respawn
        void Reset() override
        {
            if (me->GetDBTableGUIDLow() == GUID_GUARD_AT_CITY_GATE)
                tSay = DELAY_SAY_GILNEAS_CITY_GUARD_GATE; //Reset timer
        }

        void UpdateAI(uint32 diff) override
        {
            //Out of combat and
            if (me->GetDBTableGUIDLow() == GUID_GUARD_AT_CITY_GATE)
            {
                //Timed say
                if (tSay <= diff)
                {
                    Talk(0);
                    tSay = DELAY_SAY_GILNEAS_CITY_GUARD_GATE; //Reset timer
                }
                else
                    tSay -= diff;
            }
        }
    };
};

//Phase 2
/*######
## npc_gilneas_city_guard_phase2
######*/

class npc_gilneas_city_guard_phase2 : public CreatureScript
{
public:
    npc_gilneas_city_guard_phase2() : CreatureScript("npc_gilneas_city_guard_phase2") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_gilneas_city_guard_phase2AI (creature);
    }

    struct npc_gilneas_city_guard_phase2AI : public ScriptedAI
    {
        npc_gilneas_city_guard_phase2AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSeek;

        void Reset() override
        {
            tSeek      = urand(1000, 2000);
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY1H);   // on guard at his post
        }

        void JustReachedHome() override
        {
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY1H);
        }

        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (who->IsPlayer())
            {
                me->getThreatManager().resetAllAggro();
                who->AddThreat(me, 1.0f);
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->isPet())
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->GetEntry() == NPC_RAMPAGING_WORGEN_1 && me->HealthBelowPct(AI_MIN_HP))
                damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSeek <= diff)
            {
                tSeek = urand(1000, 2000); //optimize cpu load, seeking only sometime between 1 and 2 seconds

                Position const& home = me->GetHomePosition();
                if (me->IsAlive() && !me->isInCombat() && !me->IsInEvadeMode())
                {
                    // The fights stay at the guard's post: once his worgen is dead he takes on the next one near
                    // the post, or walks back to it.
                    if (Creature* enemy = FindWorgenNear(home))
                        AttackStart(enemy);
                    else if (me->GetDistance(home) > 2.0f && me->GetMotionMaster()->GetCurrentMovementGeneratorType() != HOME_MOTION_TYPE)
                        me->GetMotionMaster()->MoveTargetedHome();
                }
                else if (Unit* victim = me->getVictim())
                    if (!victim->IsPlayer() && !victim->isPet() && me->GetDistance(home) > 25.0f)
                        EnterEvadeMode();   // a worgen led him away from his post
            }
            else
                tSeek -= diff;

            if (!UpdateVictim())
                return;
            else
                DoMeleeAttackIfReady();
        }

        Creature* FindWorgenNear(Position const& home)
        {
            std::list<Creature*> worgens;
            me->GetCreatureListWithEntryInGrid(worgens, NPC_RAMPAGING_WORGEN_1, 35.0f);

            Creature* nearest = nullptr;
            float nearestDist = 16.0f;
            for (Creature* worgen : worgens)
            {
                if (!worgen->IsAlive() || !me->IsValidAttackTarget(worgen))
                    continue;

                // worgen at work and wandering worgen are scenery: only the worgen of the posts are fought
                CreatureAddon const* addon = worgen->GetCreatureAddon();
                if ((addon && addon->emote) || worgen->GetDefaultMovementType() == RANDOM_MOTION_TYPE)
                    continue;

                float const dist = worgen->GetDistance(home);
                if (dist < nearestDist)
                {
                    nearestDist = dist;
                    nearest = worgen;
                }
            }
            return nearest;
        }
    };
};

/*######
## npc_prince_liam_greymane_phase2
######*/

class npc_prince_liam_greymane_phase2 : public CreatureScript
{
public:
    npc_prince_liam_greymane_phase2() : CreatureScript("npc_prince_liam_greymane_phase2") {}

    bool OnQuestReward(Player* player, Creature* creature, Quest const* quest, uint32 opt)
    {
        if (quest->GetQuestId() == QUEST_SOMETHINGS_AMISS || quest->GetQuestId() == QUEST_ALL_HELL_BREAKS_LOOSE || quest->GetQuestId() == QUEST_EVAC_MERC_SQUA)
        {
            if (creature->isQuestGiver())
            {
                player->TalkedToCreature(creature->GetEntry(), creature->GetGUID());
                player->PrepareGossipMenu(creature, 0 ,true);
                player->SendPreparedGossip(creature);
            }
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_prince_liam_greymane_phase2AI (creature);
    }

    struct npc_prince_liam_greymane_phase2AI : public ScriptedAI
    {
        npc_prince_liam_greymane_phase2AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tYell, tSeek;
        bool doYell;

        void Reset() override
        {
            tSeek     = urand(1000, 2000);
            doYell    = true;
            tYell     = DELAY_YELL_PRINCE_LIAM_GREYMANE;
        }

        //There is NO phase shift here!!!!
        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (who->GetTypeId() == TYPEID_PLAYER)
            {
                me->getThreatManager().resetAllAggro();
                who->AddThreat(me, 1.0f);
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->isPet())
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->GetEntry() == NPC_RAMPAGING_WORGEN_1 && me->HealthBelowPct(AI_MIN_HP))
                damage = 0;
        }

        void UpdateAI(uint32 diff)
        {
            //If creature has no target
            if (!UpdateVictim())
            {
                if (tSeek <= diff)
                {
                    //Find worgen nearby
                    if (me->IsAlive() && !me->isInCombat() && (me->GetDistance2d(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()) <= 1.0f))
                        if (Creature* enemy = me->FindNearestCreature(NPC_RAMPAGING_WORGEN_1, 16.0f, true))
                            me->AI()->AttackStart(enemy);

                    tSeek = urand(1000, 2000);//optimize cpu load
                }
                else
                    tSeek -= diff;

                //Yell only once after Reset()
                if (doYell)
                {
                    //Yell Timer
                    if (tYell <= diff)
                    {
                        Talk(0);
                        doYell = false;
                    }
                    else
                        tYell -= diff;
                }
            }
            else
            {
                DoMeleeAttackIfReady();//Stop yell timer on combat
                doYell = false;
            }
        }
    };
};

/*######
## npc_gwen_armstead_p2
######*/

class npc_gwen_armstead_p2 : public CreatureScript
{
public:
    npc_gwen_armstead_p2() : CreatureScript("npc_gwen_armstead_p2") {}

    bool OnQuestReward(Player* player, Creature* creature, Quest const* quest, uint32 opt)
    {
        if (quest->GetQuestId() == QUEST_ROYAL_ORDERS)
        {
            if (creature->isQuestGiver())
            {
                player->TalkedToCreature(creature->GetEntry(), creature->GetGUID());
                player->PrepareGossipMenu(creature, 0 ,true);
                player->SendPreparedGossip(creature);
            }
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_gwen_armstead_p2AI(creature);
    }

    // Reassures the townsfolk gathered at the Military District from time to time.
    struct npc_gwen_armstead_p2AI : public ScriptedAI
    {
        npc_gwen_armstead_p2AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tTalk = urand(10000, 30000);

        void UpdateAI(uint32 diff) override
        {
            if (UpdateVictim())
            {
                DoMeleeAttackIfReady();
                return;
            }

            if (tTalk > diff)
            {
                tTalk -= diff;
                return;
            }

            tTalk = urand(45000, 90000);
            if (me->FindNearestPlayer(30.0f))
                Talk(0);
        }
    };
};

/*######
## npc_rampaging_worgen
######*/

static constexpr uint32 ITEM_GILNEAS_POTION = 2198;   // potion held by the worgen alchemist

class npc_rampaging_worgen : public CreatureScript
{
public:
    npc_rampaging_worgen() : CreatureScript("npc_rampaging_worgen") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_rampaging_worgenAI (pCreature);
    }

    struct npc_rampaging_worgenAI : public ScriptedAI
    {
        npc_rampaging_worgenAI(Creature *c) : ScriptedAI(c) {}

        uint32 tEnrage;
        uint32 dmgCount;
        uint32 tAnimate;
        uint32 tSound;
        uint32 tSeek = 0;
        uint32 tIdle = 0;        // next wander leg or next potion
        uint32 workEmote = 0;    // a worgen at work (creature_addon emote): part of the scenery, not of the fights
        bool showingPotion = false;
        bool playSound;

        void Reset() override
        {
            CreatureAddon const* addon = me->GetCreatureAddon();
            workEmote = addon ? addon->emote : 0;
            // a worgen at work keeps at it: the guards leave it alone and it leaves them alone, players can still fight it
            if (workEmote)
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
            showingPotion = false;
            tIdle = urand(2000, 6000);
            tSeek = urand(1000, 2000);
            tEnrage = 0;
            dmgCount = 0;
            tAnimate = DELAY_ANIMATE;
            tSound = DELAY_SOUND;
            playSound = false;
        }

        void DamageDealt(Unit* target, uint32& damage, DamageEffectType /*damageType*/) override
        {
            if (target->IsUnit())
                dmgCount++;
        }

        void DamageTaken(Unit * pWho, uint32 &uiDamage, DamageEffectType /*dmgType*/) override
        {
            if (pWho->IsPlayer())
            {
                me->getThreatManager().resetAllAggro();
                pWho->AddThreat(me, 100000.0f);
                me->AddThreat(pWho, 100000.0f);
                me->AI()->AttackStart(pWho);
                dmgCount = 0;
            }
            else if (pWho->isPet())
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(pWho, 100000.0f);
                me->AI()->AttackStart(pWho);
                dmgCount = 0;
            }
            else if (!IsRealFight())
                uiDamage = 0;
        }

        // The Frenzied Stalkers and the Northgate Rebels at the cathedral (Last Stand) really fight: both sides take damage.
        bool IsRealFight() const { return me->GetEntry() == NPC_FRENZIED_STALKER; }

        void SpellHit(Unit* source, SpellInfo const* spell) override
        {
            if (source)
            {
                Player* player = source->ToPlayer();
                if(!player)
                    return;

                switch (spell->Id)
                {
                    case 589: 
                    case 172: 
                    case 100:
                    case 8921:
                    {
                        player->KilledMonsterCredit(44175, ObjectGuid::Empty);
                        break;
                    }
                    default:
                        break;
                }
            }
        }
        
        bool IsWanderer() const { return me->GetDefaultMovementType() == RANDOM_MOTION_TYPE && me->GetRespawnRadius() > 0.0f; }

        void JustReachedHome() override
        {
            if (workEmote)
                me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, workEmote);
        }

        // A short smooth loop around its spawn point instead of the random generator's sharp back-and-forth legs.
        void Wander()
        {
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == RANDOM_MOTION_TYPE)
                me->GetMotionMaster()->MoveIdle();

            Position const& home = me->GetHomePosition();
            float const radius = std::min(me->GetRespawnRadius(), 6.0f);
            float angle = me->GetAngle(&home) + float(M_PI) + frand(-1.0f, 1.0f);
            float const turn = urand(0, 1) ? 1.0f : -1.0f;

            Movement::PointsArray path;
            path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            for (uint8 i = 0; i < 4; ++i)
            {
                angle += turn * frand(0.7f, 1.3f);
                float const dist = frand(radius * 0.4f, radius);
                float x = home.GetPositionX() + std::cos(angle) * dist;
                float y = home.GetPositionY() + std::sin(angle) * dist;
                float z = home.GetPositionZ();
                me->UpdateGroundPositionZ(x, y, z);
                G3D::Vector3 const& last = path.back();
                if (std::fabs(z - last.z) > 2.0f || !me->GetMap()->isInLineOfSight(last.x, last.y, last.z + 1.5f, x, y, z + 1.5f, me->GetPhases(), VMAP::ModelIgnoreFlags::Nothing))
                    continue;   // a wall, a crate or a step between the two points
                path.emplace_back(x, y, z);
            }

            if (path.size() < 3)
            {
                tIdle = urand(2000, 4000);
                return;
            }

            Movement::MoveSplineInit init(*me);
            init.MovebyPath(path);
            init.SetSmooth();
            init.SetWalk(true);
            tIdle = std::max<int32>(init.Launch(), 1000) + urand(1000, 5000);
        }

        // The alchemist takes a potion out from time to time and puts it back.
        void UpdateWork(uint32 diff)
        {
            if (workEmote != EMOTE_STATE_USESTANDING)
                return;

            if (tIdle > diff)
            {
                tIdle -= diff;
                return;
            }

            if (!showingPotion)
            {
                me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, 0);
                me->SetVirtualItem(0, ITEM_GILNEAS_POTION);
                me->HandleEmoteCommand(EMOTE_ONESHOT_USE_STANDING);
                showingPotion = true;
                tIdle = 4000;
            }
            else
            {
                me->SetVirtualItem(0, 0);
                me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, workEmote);
                showingPotion = false;
                tIdle = urand(15000, 30000);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
            {
                if (!me->IsAlive() || me->IsInEvadeMode())
                    return;

                if (workEmote)
                {
                    UpdateWork(diff);
                    return;
                }

                if (IsWanderer())
                {
                    if (tIdle <= diff)
                        Wander();
                    else
                        tIdle -= diff;
                    return;
                }

                // A worgen of a post (respawned, or its player gone) goes for the nearest guard, or for Sergeant
                // Cleese at the Military District, so the city stays at war around the posts.
                if (tSeek <= diff)
                {
                    tSeek = urand(1000, 2000);
                    Creature* target = nullptr;
                    for (uint32 entry : { NPC_GILNEAS_CITY_GUARD, NPC_SERGEANT_CLEESE })
                        if (Creature* defender = me->FindNearestCreature(entry, 12.0f, true))
                            if (me->IsValidAttackTarget(defender) && (!target || me->GetDistance(defender) < me->GetDistance(target)))
                                target = defender;
                    if (target)
                        AttackStart(target);
                }
                else
                    tSeek -= diff;
                return;
            }

            // Against the city's defenders the fight is staged: the worgen keeps all its health.
            Unit* victim = me->getVictim();
            if (!IsRealFight() && !victim->IsPlayer() && !victim->isPet() && me->GetHealth() < me->GetMaxHealth())
                me->SetFullHealth();

            // Myriam Spellwaker's frostbolts never draw a worgen off Sergeant Cleese.
            if (me->getVictim()->GetEntry() == NPC_MYRIAM_SPELLWALKER)
            {
                Unit* myriam = me->getVictim();
                me->getThreatManager().modifyThreatPercent(myriam, -100);
                if (Creature* cleese = me->FindNearestCreature(NPC_SERGEANT_CLEESE, 30.0f, true))
                    AttackStart(cleese);
                if (me->getVictim() == myriam)
                    EnterEvadeMode();
                return;
            }

            if (tEnrage <= diff)
            {
                if (me->GetHealthPct() <= 30)
                {
                    DoCast(me, SPELL_ENRAGE);
                    tEnrage = CD_ENRAGE;
                }
            }
            else
                tEnrage -= diff;

            //play attack sound
            if (playSound == true) tSound -= diff;

            if (tSound <= diff)
            {
                me->PlayDistanceSound(SOUND_SWORD_PLATE);
                tSound = DELAY_SOUND;
                playSound = false;
            }
            
            if (dmgCount < 2 || IsRealFight())
                DoMeleeAttackIfReady();
            else if (me->getVictim()->GetTypeId() == TYPEID_PLAYER)
                dmgCount = 0;
            else if (me->getVictim()->isPet())
                dmgCount = 0;
            else
            {
                if (tAnimate <= diff)
                {
                    me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
                    tAnimate = DELAY_ANIMATE;
                    playSound = true;
                }
                else
                    tAnimate -= diff;
            }
        }
    };
};

/*######
## npc_rampaging_worgen2
######*/

class npc_rampaging_worgen2 : public CreatureScript
{
public:
    npc_rampaging_worgen2() : CreatureScript("npc_rampaging_worgen2") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_rampaging_worgen2AI (creature);
    }

    struct npc_rampaging_worgen2AI : public ScriptedAI
    {
        npc_rampaging_worgen2AI(Creature* creature) : ScriptedAI(creature) {}

        uint16 tRun, tEnrage;
        bool onceRun, willCastEnrage;
        float x, y, z;

        void JustRespawned() override
        {
            tEnrage = 0;
            tRun = 500;
            onceRun = true;
            x = me->m_positionX + cos(me->GetOrientation())*8;
            y = me->m_positionY + sin(me->GetOrientation())*8;
            z = me->m_positionZ;
            willCastEnrage = urand(0, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (tRun <= diff && onceRun)
            {
                me->GetMotionMaster()->MoveCharge(x, y, z, 8);
                onceRun = false;
            }
            else
                tRun -= diff;

            if (!UpdateVictim())
                return;

            if (tEnrage <= diff)
            {
                if (me->GetHealthPct() <= 30 && willCastEnrage)
                {
                    me->MonsterTextEmote(-106, ObjectGuid::Empty);
                    DoCast(me, SPELL_ENRAGE, false);
                    tEnrage = CD_ENRAGE;
                }
            }
            else
                tEnrage -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## go_merchant_square_door
######*/

class go_merchant_square_door : public GameObjectScript
{
public:
    go_merchant_square_door() : GameObjectScript("go_merchant_square_door") {}

    // state lives in the AI so every door has its own timers
    struct go_merchant_square_doorAI : public GameObjectAI
    {
        explicit go_merchant_square_doorAI(GameObject* go) : GameObjectAI(go) {}

        float x = 0.0f, y = 0.0f, z = 0.0f, wx = 0.0f, wy = 0.0f, angle = 0.0f;
        uint32 questCreditTimer = 0;
        uint32 doorTimer = 0;
        uint8 spawnKind = 0;
        bool opened = false;
        ObjectGuid playerGuid;

        void Open(Player* player)
        {
            playerGuid       = player->GetGUID();
            opened           = true;
            questCreditTimer = 3000;
            go->SetGoState(GO_STATE_ACTIVE);
            doorTimer = DOOR_TIMER;
            spawnKind = urand(1, 3); //1, 2=citizen, 3=citizen&worgen (66%, 33%)
            angle = go->GetOrientation();
            x = go->GetPositionX()-cos(angle)*2;
            y = go->GetPositionY()-sin(angle)*2;
            z = go->GetPositionZ();
            wx = x-cos(angle)*2;
            wy = y-sin(angle)*2;

            if (Creature* spawnedCreature = go->SummonCreature(spawnKind < 3 ? NPC_FRIGHTENED_CITIZEN_1 : NPC_FRIGHTENED_CITIZEN_2, x, y, z, angle, TEMPSUMMON_TIMED_DESPAWN, SUMMON1_TTL))
            {
                spawnedCreature->SetPhaseMask(6, 1);
                spawnedCreature->Respawn(1);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (opened)
            {
                if (questCreditTimer > diff)
                    questCreditTimer -= diff;
                else
                {
                    opened = false;
                    Player* player = ObjectAccessor::GetPlayer(*go, playerGuid);

                    if (player)
                        player->KilledMonsterCredit(35830, ObjectGuid::Empty);

                    if (spawnKind == 3)
                    {
                        if (Creature* spawnedCreature = go->SummonCreature(NPC_RAMPAGING_WORGEN_2, wx, wy, z, angle, TEMPSUMMON_TIMED_DESPAWN, SUMMON1_TTL))
                        {
                            spawnedCreature->SetPhaseMask(6, 1);
                            spawnedCreature->Respawn(1);
                            spawnedCreature->getThreatManager().resetAllAggro();
                            if (player)
                            {
                                player->AddThreat(spawnedCreature, 1.0f);
                                spawnedCreature->AddThreat(player, 1.0f);
                            }
                        }
                    }
                }
            }

            if (doorTimer)
            {
                if (doorTimer > diff)
                    doorTimer -= diff;
                else
                {
                    doorTimer = 0;
                    if (go->GetGoState() == GO_STATE_ACTIVE)
                        go->SetGoState(GO_STATE_READY);
                }
            }
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_merchant_square_doorAI(go);
    }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (player->GetQuestStatus(QUEST_EVAC_MERC_SQUA) == QUEST_STATUS_INCOMPLETE && go->GetGoState() == GO_STATE_READY)
        {
            if (auto ai = dynamic_cast<go_merchant_square_doorAI*>(go->AI()))
            {
                ai->Open(player);
                return true;
            }
        }
        return false;
    }
};

/*######
## npc_frightened_citizen
######*/

struct Point
{
    float x, y;
};

struct WayPointID
{
    int pathID, pointID;
};

struct Paths
{
    uint8 pointsCount[8]; //pathID, pointsCount
    Point paths[8][10];   //pathID, pointID, Point
};

class npc_frightened_citizen : public CreatureScript
{
public:
    npc_frightened_citizen() : CreatureScript("npc_frightened_citizen") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_frightened_citizenAI (creature);
    }

    struct npc_frightened_citizenAI : public ScriptedAI
    {
        npc_frightened_citizenAI(Creature* creature) : ScriptedAI(creature) {}

        uint16 tRun, tRun2, tSay;
        bool onceRun, onceRun2, onceGet, onceSay;
        float x, y, z;
        WayPointID nearestPointID;
        Paths paths;

        Paths LoadPaths()
        {
            paths.pointsCount[0] = 7;
            paths.paths[0][0].x = -1544.83f; paths.paths[0][0].y = 1429.68f;
            paths.paths[0][1].x = -1554.44f; paths.paths[0][1].y = 1409.34f;
            paths.paths[0][2].x = -1554.34f; paths.paths[0][2].y = 1388.02f;
            paths.paths[0][3].x = -1557.97f; paths.paths[0][3].y = 1361.57f;
            paths.paths[0][4].x = -1560.59f; paths.paths[0][4].y = 1333.97f;
            paths.paths[0][5].x = -1568.32f; paths.paths[0][5].y = 1327.29f;
            paths.paths[0][6].x = -1577.35f; paths.paths[0][6].y = 1317.59f;

            paths.pointsCount[1] = 10;
            paths.paths[1][0].x = -1463.96f; paths.paths[1][0].y = 1429.41f;
            paths.paths[1][1].x = -1429.19f; paths.paths[1][1].y = 1422.41f;
            paths.paths[1][2].x = -1419.33f; paths.paths[1][2].y = 1419.23f;
            paths.paths[1][3].x = -1406.90f; paths.paths[1][3].y = 1416.03f;
            paths.paths[1][4].x = -1403.28f; paths.paths[1][4].y = 1401.21f;
            paths.paths[1][5].x = -1407.48f; paths.paths[1][5].y = 1375.36f;
            paths.paths[1][6].x = -1502.08f; paths.paths[1][6].y = 1342.68f;
            paths.paths[1][7].x = -1537.70f; paths.paths[1][7].y = 1330.3f;
            paths.paths[1][8].x = -1562.15f; paths.paths[1][8].y = 1319.15f;
            paths.paths[1][9].x = -1577.96f; paths.paths[1][9].y = 1316.79f;

            return paths;
        }

        void MultiDistanceMeter(Point *p, uint8 pointsCount, float *dist)
        {
            for (uint8 i = 0; i <= (pointsCount-1); i++)
                dist[i] = me->GetDistance2d(p[i].x, p[i].y);
        }

        WayPointID GetNearestPoint(Paths paths)
        {
            WayPointID nearestPointID;
            float dist[PATHS_COUNT][10], lowestDists[PATHS_COUNT];
            uint8 nearestPointsID[PATHS_COUNT], lowestDist;
            for (uint8 i = 0; i <= PATHS_COUNT-1; i++)
            {
                MultiDistanceMeter(paths.paths[i], paths.pointsCount[i], dist[i]);
                for (uint8 j = 0; j <= paths.pointsCount[i]-1; j++)
                {
                    if (j == 0)
                    {
                        lowestDists[i] = dist[i][j];
                        nearestPointsID[i] = j;
                    }
                    else if (lowestDists[i] > dist[i][j])
                    {
                        lowestDists[i] = dist[i][j];
                        nearestPointsID[i] = j;
                    }
                }
            }
            for (uint8 i = 0; i < PATHS_COUNT; i++)
            {
                if (i == 0)
                {
                    lowestDist = lowestDists[i];
                    nearestPointID.pointID = nearestPointsID[i];
                    nearestPointID.pathID = i;
                }
                else if (lowestDist > lowestDists[i])
                {
                    lowestDist = lowestDists[i];
                    nearestPointID.pointID = nearestPointsID[i];
                    nearestPointID.pathID = i;
                }
            }
            return nearestPointID;
        }

        void JustRespawned() override
        {
            paths          = LoadPaths();
            tRun           = 500;
            tRun2          = 2500;
            tSay           = 1000;
            onceRun = onceRun2 = onceSay = onceGet = true;
            x = me->m_positionX + cos(me->GetOrientation())*5;
            y = me->m_positionY + sin(me->GetOrientation())*5;
            z = me->m_positionZ;
        }

        void UpdateAI(uint32 diff) override
        {
            if (tRun <= diff && onceRun)
            {
                me->GetMotionMaster()->MoveCharge(x, y, z, 8);
                onceRun = false;
            }
            else
                tRun -= diff;

            if (tSay <= diff && onceSay)
            {
                Talk(0);
                onceSay = false;
            }
            else
                tSay -= diff;

            if (tRun2 <= diff)
            {
                if (onceGet)
                {
                    nearestPointID = GetNearestPoint(paths);
                    onceGet = false;
                }
                else
                {
                    if (me->GetDistance2d(paths.paths[nearestPointID.pathID][nearestPointID.pointID].x, paths.paths[nearestPointID.pathID][nearestPointID.pointID].y) > 1)
                        me->GetMotionMaster()->MoveCharge(paths.paths[nearestPointID.pathID][nearestPointID.pointID].x, paths.paths[nearestPointID.pathID][nearestPointID.pointID].y, z, 8);
                    else
                        nearestPointID.pointID ++;

                    if (nearestPointID.pointID >= paths.pointsCount[nearestPointID.pathID])
                        me->DespawnOrUnsummon();
                }
            }
            else
                tRun2 -= diff;
        }
    };
};

/*######
## npc_sergeant_cleese
######*/

class npc_sergeant_cleese : public CreatureScript
{
public:
    npc_sergeant_cleese() : CreatureScript("npc_sergeant_cleese") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_sergeant_cleeseAI (creature);
    }

    struct npc_sergeant_cleeseAI : public ScriptedAI
    {
        npc_sergeant_cleeseAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSeek;

        void Reset() override
        {
            tSeek   = urand(1000, 2000);
        }

        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (who->IsPlayer())
            {
                me->getThreatManager().resetAllAggro();
                who->AddThreat(me, 1.0f);
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->isPet())
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->GetEntry() == NPC_BLOODFANG_WORGEN) // a staged fight: the worgen never hurt him
                damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSeek <= diff)
            {
                if ((me->IsAlive()) && (!me->isInCombat() && (me->GetDistance2d(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()) <= 1.0f)))
                    if (Creature* enemy = me->FindNearestCreature(NPC_BLOODFANG_WORGEN, 10.0f, true))
                        me->AI()->AttackStart(enemy);
                tSeek = urand(1000, 2000); //optimize cpu load, seeking only sometime between 1 and 2 seconds
            }
            else
                tSeek -= diff;

            if (!UpdateVictim())
                return;
            else
                DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_gilnean_royal_guard
######*/

class npc_gilnean_royal_guard : public CreatureScript
{
public:
    npc_gilnean_royal_guard() : CreatureScript("npc_gilnean_royal_guard") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_gilnean_royal_guardAI (creature);
    }

    struct npc_gilnean_royal_guardAI : public ScriptedAI
    {
        npc_gilnean_royal_guardAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSeek;

        void Reset() override
        {
            tSeek = urand(1000, 2000);
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY1H);   // on guard at his post
        }

        void JustReachedHome() override
        {
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY1H);
        }

        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/)
        {
            if (who->GetTypeId() == TYPEID_PLAYER)
            {
                me->getThreatManager().resetAllAggro();
                who->AddThreat(me, 1.0f);
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->isPet())
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (me->HealthBelowPct(AI_MIN_HP) && who->GetEntry() == NPC_BLOODFANG_WORGEN)
                damage = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSeek <= diff)
            {
                if ((me->IsAlive()) && (!me->isInCombat() && (me->GetDistance2d(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()) <= 1.0f)))
                    if (Creature* enemy = me->FindNearestCreature(NPC_BLOODFANG_WORGEN, 16.0f, true))
                        me->AI()->AttackStart(enemy);
                tSeek = urand(1000, 2000); //optimize cpu load, seeking only sometime between 1 and 2 seconds
            }
            else
                tSeek -= diff;

            if (!UpdateVictim())
                return;
            else
                DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_mariam_spellwalker
######*/

class npc_mariam_spellwalker : public CreatureScript
{
public:
    npc_mariam_spellwalker() : CreatureScript("npc_mariam_spellwalker") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_mariam_spellwalkerAI (creature);
    }

    struct npc_mariam_spellwalkerAI : public ScriptedAI
    {
        npc_mariam_spellwalkerAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSeek;
        uint32 tFrostbolt = 0;

        void Reset() override
        {
            tSeek = urand(1000, 2000);
            tFrostbolt = 0;
        }

        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (who->GetEntry() == NPC_BLOODFANG_WORGEN) // a staged fight: the worgen never hurt her
                damage = 0;
        }

        // She shoots the worgen from where she stands, so the fight at Sergeant Cleese does not move.
        void AttackStart(Unit* who) override
        {
            if (who && who->GetEntry() == NPC_BLOODFANG_WORGEN)
                AttackStartNoMove(who);
            else
                ScriptedAI::AttackStart(who);
        }

        // Only a worgen already at grips with Sergeant Cleese: the worgen go for him, never for her.
        Creature* FindWorgenOnCleese() const
        {
            std::list<Creature*> worgens;
            me->GetCreatureListWithEntryInGrid(worgens, NPC_BLOODFANG_WORGEN, 30.0f);
            Creature* nearest = nullptr;
            for (Creature* worgen : worgens)
                if (worgen->IsAlive() && worgen->getVictim() && worgen->getVictim()->GetEntry() == NPC_SERGEANT_CLEESE)
                    if (!nearest || me->GetDistance(worgen) < me->GetDistance(nearest))
                        nearest = worgen;
            return nearest;
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSeek <= diff)
            {
                if (me->IsAlive() && !me->isInCombat() && me->GetDistance2d(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()) <= 1.0f)
                    if (Creature* enemy = FindWorgenOnCleese())
                        AttackStart(enemy);
                tSeek = urand(1000, 2000);
            }
            else tSeek -= diff;

            if (!UpdateVictim())
                return;

            // a mage: Frostbolt every 3 seconds, the worgen take no damage from her (npc_rampaging_worgen)
            if (tFrostbolt <= diff)
            {
                if (!me->HasUnitState(UNIT_STATE_CASTING))
                {
                    if (me->getVictim()->GetEntry() == NPC_BLOODFANG_WORGEN)
                        me->CastCustomSpell(SPELL_FROSTBOLT, SPELLVALUE_BASE_POINT0, 0, me->getVictim(), false); // a staged fight
                    else
                        DoCastVictim(SPELL_FROSTBOLT);
                    tFrostbolt = 3000;
                }
            }
            else
                tFrostbolt -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

/* QUEST - 14154 - By The Skin of His Teeth - START */

/*######
## npc_sean_dempsey
######*/

class npc_sean_dempsey : public CreatureScript
{
public:
    npc_sean_dempsey() : CreatureScript("npc_sean_dempsey") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_sean_dempseyAI (creature);
    }

    struct npc_sean_dempseyAI : public ScriptedAI
    {
        npc_sean_dempseyAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSummon, tEvent_Timer, tWave_Time;
        bool EventActive, RunOnce;
        ObjectGuid playerGuid;   // the player who accepted the quest

        void Reset() override
        {
            EventActive      = false;
            RunOnce          = true;
            tSummon          = 0;
            tEvent_Timer     = 0;
            tWave_Time       = urand(9000, 15000); // How often we spawn
            me->SetReactState(REACT_PASSIVE); // wounded, lies on the roof for the whole event
        }

        // own summons only: static runts (35456) stand on the next roof
        std::list<Creature*> GetOwnWorgen() const
        {
            std::list<Creature*> own;
            for (uint32 entry : { NPC_WORGEN_ALPHA_C1, NPC_WORGEN_ALPHA_C2, NPC_WORGEN_RUNT_C1, NPC_WORGEN_RUNT_C2 })
            {
                std::list<Creature*> worgen;
                me->GetCreatureListWithEntryInGrid(worgen, entry, 100.0f);
                for (Creature* creature : worgen)
                    if (creature->IsAlive() && creature->isSummon() && creature->ToTempSummon()->GetSummonerGUID() == me->GetGUID())
                        own.push_back(creature);
            }
            return own;
        }

        // Summons only despawn out of combat, so without a cap the waves pile up on a level 2-3 player.
        uint32 CountAliveWorgen() const { return uint32(GetOwnWorgen().size()); }

        // The quest is over (completed, failed or abandoned): no more waves, and the worgen still on the roofs leave.
        void EndEvent()
        {
            EventActive = false;
            tEvent_Timer = 0;
            for (Creature* worgen : GetOwnWorgen())
                worgen->DespawnOrUnsummon(500);
        }

        void StartEvent(Player* player)
        {
            playerGuid = player->GetGUID();
            EventActive = true;
            tEvent_Timer = Event_Time; // Event lasts for 2 minutes - We'll stop spawning a few seconds short (Blizz-like)
        }

        void SummonNextWave()
        {
            if (!EventActive)
                return;

            if (RunOnce) // Our inital spawn should always be the same
            {
                me->SummonCreature(NPC_WORGEN_ALPHA_C2, SW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                me->SummonCreature(NPC_WORGEN_ALPHA_C1, NW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                RunOnce = false;
                return;
            }

            if (CountAliveWorgen() >= MAX_ALIVE_ROOF_WORGEN)
                return;

            switch (urand(1, 5)) // After intial wave, wave spawns should be random
            {
                case 1: // One Alpha on SW Roof and One Alpha on NW Roof
                    me->SummonCreature(NPC_WORGEN_ALPHA_C2, SW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    me->SummonCreature(NPC_WORGEN_ALPHA_C1, NW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    break;
                case 2: // Two Runts on NW Roof (the old loop without braces summoned six)
                    me->SummonCreature(NPC_WORGEN_RUNT_C1, NW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    me->SummonCreature(NPC_WORGEN_RUNT_C1, NW_ROOF_SPAWN_LOC_2, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    break;
                case 3: // Two Runts on SW Roof
                    me->SummonCreature(NPC_WORGEN_RUNT_C2, SW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    me->SummonCreature(NPC_WORGEN_RUNT_C2, SW_ROOF_SPAWN_LOC_2, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    break;
                case 4: // One Alpha on SW Roof and One Alpha on N Roof
                    me->SummonCreature(NPC_WORGEN_ALPHA_C2, SW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    me->SummonCreature(NPC_WORGEN_ALPHA_C1, N_ROOF_SPAWN_LOC, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    break;
                case 5: // One Runt on SW Roof and one on NW Roof
                    me->SummonCreature(NPC_WORGEN_RUNT_C2, SW_ROOF_SPAWN_LOC_1, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    me->SummonCreature(NPC_WORGEN_RUNT_C1, NW_ROOF_SPAWN_LOC_2, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, WORGEN_EVENT_SPAWNTIME);
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!EventActive)
                return;
            else
            {
                Player* player = ObjectAccessor::GetPlayer(*me, playerGuid);
                if (!player || player->GetQuestStatus(QUEST_BY_THE_SKIN_ON_HIS_TEETH) != QUEST_STATUS_INCOMPLETE)
                {
                    EndEvent();
                    return;
                }

                if (tEvent_Timer <= diff)
                {
                    EventActive = false;
                    tEvent_Timer = 0;
                    return;
                }
                else // Event is still active
                {
                    tEvent_Timer -= diff;
                    if (tSummon <= diff) // Time for next spawn wave
                    {
                        SummonNextWave(); // Activate next spawn wave
                        tSummon = tWave_Time; // Reset our spawn timer
                    }
                    else
                        tSummon -= diff;
                }
            }
        }
    };
};

/*######
## npc_lord_darius_crowley_c1
######*/

class npc_lord_darius_crowley_c1 : public CreatureScript
{
public:
    npc_lord_darius_crowley_c1() : CreatureScript("npc_lord_darius_crowley_c1") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
    {
        if (quest->GetQuestId() == QUEST_BY_THE_SKIN_ON_HIS_TEETH)
        {
            creature->CastSpell(player, SPELL_BY_THE_SKIN_ON_HIS_TEETH, true);
            if (Creature* dempsey = GetClosestCreatureWithEntry(creature, NPC_SEAN_DEMPSEY, 100.0f))
                CAST_AI(npc_sean_dempsey::npc_sean_dempseyAI, dempsey->AI())->StartEvent(player);
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_lord_darius_crowley_c1AI (creature);
    }

    struct npc_lord_darius_crowley_c1AI : public ScriptedAI
    {
        npc_lord_darius_crowley_c1AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tAttack;

        void Reset() override
        {
            tAttack = urand(1700, 2400);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
            {
                // Reset home if no target
                me->GetMotionMaster()->MoveCharge(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY(), me->GetHomePosition().GetPositionZ(), 8.0f);
                me->SetOrientation(me->GetHomePosition().GetOrientation()); // Reset to my original orientation
                return;
            }

            if (tAttack <= diff) // If we have a target, and it is time for our attack
            {
                if (me->IsWithinMeleeRange(me->getVictim()))
                {
                    switch (urand(0, 2)) // Perform one of 3 random attacks
                    {
                        case 0: // Do Left Hook
                            if (me->GetOrientation() > 2.0f && me->GetOrientation() < 3.0f || me->GetOrientation() > 5.0f && me->GetOrientation() < 6.0f) 
                            {
                                if (auto victim = me->getVictim())
                                    DoCast(victim, SPELL_LEFT_HOOK, true);
                            }
                                tAttack = urand(1700, 2400);
                            break;

                        case 1: // Do Demoralizing Shout
                            if (auto victim = me->getVictim())
                                DoCast(victim, SPELL_DEMORALIZING_SHOUT, true);
                            tAttack = urand(1700, 2400);
                            break;

                        case 2: // Do Snap Kick
                            if (auto victim = me->getVictim())
                                DoCast(victim, SPELL_SNAP_KICK, true);

                            tAttack = urand(1700, 2400);
                            break;
                    }
                }
                else
                {
                    if (auto victim = me->getVictim())
                        me->GetMotionMaster()->MoveChase(victim);
                }
            }
            else // If we have a target but our attack timer is still not ready, do regular attack
            {
                tAttack -= diff;
                DoMeleeAttackIfReady();
            }
        }
    };
};

/*######
## npc_worgen_runt_c1
######*/

class npc_worgen_runt_c1 : public CreatureScript
{
public:
    npc_worgen_runt_c1() : CreatureScript("npc_worgen_runt_c1") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_worgen_runt_c1AI (creature);
    }

    struct npc_worgen_runt_c1AI : public ScriptedAI
    {
        npc_worgen_runt_c1AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 WaypointId, willCastEnrage, tEnrage, CommonWPCount;
        bool Run, Loc1, Loc2, Jump, Combat;

        void Reset() override
        {
            Run = Loc1 = Loc2 = Combat = Jump = false;
            WaypointId          = 0;
            tEnrage             = 0;
            willCastEnrage      = urand(0, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->GetPositionX() == -1611.40f && me->GetPositionY() == 1498.49f) // I was spawned in location 1
            {
                Run = true; // Start running across roof
                Loc1 = true;
            }
            else if (me->GetPositionX() == -1618.86f && me->GetPositionY() == 1505.68f) // I was spawned in location 2
            {
                Run = true; // Start running across roof
                Loc2 = true;
            }

            if (Run && !Jump && !Combat)
            {
                if (Loc1) // If I was spawned in Location 1
                {
                    if (WaypointId < 2)
                        me->GetMotionMaster()->MovePoint(WaypointId,NW_WAYPOINT_LOC1[WaypointId].X, NW_WAYPOINT_LOC1[WaypointId].Y, NW_WAYPOINT_LOC1[WaypointId].Z);
                }
                else if (Loc2)// If I was spawned in Location 2
                {
                    if (WaypointId < 2)
                        me->GetMotionMaster()->MovePoint(WaypointId,NW_WAYPOINT_LOC2[WaypointId].X, NW_WAYPOINT_LOC2[WaypointId].Y, NW_WAYPOINT_LOC2[WaypointId].Z);
                }
            }

            if (!Run && Jump && !Combat) // After Jump
            {
                if (me->GetPositionZ() == PLATFORM_Z) // Check that we made it to the platform
                {
                    me->GetMotionMaster()->Clear(); // Stop Movement
                    // Set our new home position so we don't try and run back to the rooftop on reset
                    me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                    Combat = true; // Start Combat
                    Jump = false; // We have already Jumped
                }
            }

            if (Combat && !Run && !Jump) // Our Combat AI
            {
                if (Player* player = me->SelectNearestPlayer(40.0f)) // Try to attack nearest player 1st (Blizz-Like)
                    AttackStart(player);
                else
                    AttackStart(me->FindNearestCreature(NPC_LORD_DARIUS_CROWLEY_C1, 40.0f)); // Attack Darius 2nd - After that, doesn't matter

                if (!UpdateVictim())
                    return;

                if (tEnrage <= diff) // Our Enrage trigger
                {
                    if (me->GetHealthPct() <= 30 && willCastEnrage)
                    {
                        me->MonsterTextEmote(-106, ObjectGuid::Empty);
                        DoCast(me, SPELL_ENRAGE, false);
                        tEnrage = CD_ENRAGE;
                    }
                }
                else
                    tEnrage -= diff;

                DoMeleeAttackIfReady();
            }
        }

        void MovementInform(uint32 Type, uint32 PointId) override
        {
            if (Type != POINT_MOTION_TYPE)
                return;

            if (Loc1)
            {
                CommonWPCount = sizeof(NW_WAYPOINT_LOC1)/sizeof(Waypoint); // Count our waypoints
            }
            else if (Loc2)
            {
                CommonWPCount = sizeof(NW_WAYPOINT_LOC2)/sizeof(Waypoint); // Count our waypoints
            }

            WaypointId = PointId+1; // Increase to next waypoint

            if (WaypointId >= CommonWPCount) // If we have reached the last waypoint
            {
                if (Loc1)
                {
                    me->GetMotionMaster()->MoveJump(-1668.52f + irand(-3, 3), 1439.69f + irand(-3, 3), PLATFORM_Z, 0.0f, 20.0f, 22.0f);
                    Loc1 = false;
                }
                else if (Loc2)
                {
                    me->GetMotionMaster()->MoveJump(-1678.04f + irand(-3, 3), 1450.88f + irand(-3, 3), PLATFORM_Z, 0.0f, 20.0f, 22.0f);
                    Loc2 = false;
                }

                Run = false; // Stop running - Regardless of spawn location
                Jump = true; // Time to Jump - Regardless of spawn location
            }
        }
    };
};

/*######
## npc_worgen_runt_c2
######*/

class npc_worgen_runt_c2 : public CreatureScript
{
public:
    npc_worgen_runt_c2() : CreatureScript("npc_worgen_runt_c2") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_worgen_runt_c2AI (creature);
    }

    struct npc_worgen_runt_c2AI : public ScriptedAI
    {
        npc_worgen_runt_c2AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 WaypointId, willCastEnrage, tEnrage, CommonWPCount;
        bool Run, Loc1, Loc2, Jump, Combat;

        void Reset() override
        {
            Run = Loc1 = Loc2 = Combat= Jump = false;
            WaypointId          = 0;
            tEnrage             = 0;
            willCastEnrage      = urand(0, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->GetPositionX() == -1732.81f && me->GetPositionY() == 1526.34f) // I was spawned in location 1
            {
                Run = true; // Start running across roof
                Loc1 = true;
            }
            else if (me->GetPositionX() == -1737.49f && me->GetPositionY() == 1526.11f) // I was spawned in location 2
            {
                Run = true; // Start running across roof
                Loc2 = true;
            }

            if (Run && !Jump && !Combat)
            {
                if (Loc1) // If I was spawned in Location 1
                {
                    if (WaypointId < 2)
                        me->GetMotionMaster()->MovePoint(WaypointId,SW_WAYPOINT_LOC1[WaypointId].X, SW_WAYPOINT_LOC1[WaypointId].Y, SW_WAYPOINT_LOC1[WaypointId].Z);
                }
                else if (Loc2)// If I was spawned in Location 2
                {
                    if (WaypointId < 2)
                        me->GetMotionMaster()->MovePoint(WaypointId,SW_WAYPOINT_LOC2[WaypointId].X, SW_WAYPOINT_LOC2[WaypointId].Y, SW_WAYPOINT_LOC2[WaypointId].Z);
                }
            }

            if (!Run && Jump && !Combat) // After Jump
            {
                if (me->GetPositionZ() == PLATFORM_Z) // Check that we made it to the platform
                {
                    me->GetMotionMaster()->Clear(); // Stop Movement
                    // Set our new home position so we don't try and run back to the rooftop on reset
                    me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                    Combat = true; // Start Combat
                    Jump = false; // We have already Jumped
                }
            }

            if (Combat && !Run && !Jump) // Our Combat AI
            {
                if (Player* player = me->SelectNearestPlayer(50.0f)) // Try to attack nearest player 1st (Blizz-Like)
                    AttackStart(player);
                else
                    AttackStart(me->FindNearestCreature(NPC_LORD_DARIUS_CROWLEY_C1, 50.0f)); // Attack Darius 2nd - After that, doesn't matter

                if (!UpdateVictim())
                    return;

                if (tEnrage <= diff) // Our Enrage trigger
                {
                    if (me->GetHealthPct() <= 30 && willCastEnrage)
                    {
                        me->MonsterTextEmote(-106, ObjectGuid::Empty);
                        DoCast(me, SPELL_ENRAGE);
                        tEnrage = CD_ENRAGE;
                    }
                }
                else
                    tEnrage -= diff;

                DoMeleeAttackIfReady();
            }
        }

        void MovementInform(uint32 Type, uint32 PointId) override
        {
            if (Type != POINT_MOTION_TYPE)
                return;

            if (Loc1)
            {
                CommonWPCount = sizeof(SW_WAYPOINT_LOC1)/sizeof(Waypoint); // Count our waypoints
            }
            else if (Loc2)
            {
                CommonWPCount = sizeof(SW_WAYPOINT_LOC2)/sizeof(Waypoint); // Count our waypoints
            }

            WaypointId = PointId+1; // Increase to next waypoint

            if (WaypointId >= CommonWPCount) // If we have reached the last waypoint
            {
                if (Loc1)
                {
                    me->GetMotionMaster()->MoveJump(-1685.521f + irand(-3, 3), 1458.48f + irand(-3, 3), PLATFORM_Z, 0.0f, 20.0f, 22.0f);
                    Loc1 = false;
                }
                else if (Loc2)
                {
                    me->GetMotionMaster()->MoveJump(-1681.81f + irand(-3, 3), 1445.54f + irand(-3, 3), PLATFORM_Z, 0.0f, 20.0f, 22.0f);
                    Loc2 = false;
                }

                Run = false; // Stop running - Regardless of spawn location
                Jump = true; // Time to Jump - Regardless of spawn location
            }
        }
    };
};

/*######
## npc_worgen_alpha_c1
######*/

class npc_worgen_alpha_c1 : public CreatureScript
{
public:
    npc_worgen_alpha_c1() : CreatureScript("npc_worgen_alpha_c1") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_worgen_alpha_c1AI (creature);
    }

    struct npc_worgen_alpha_c1AI : public ScriptedAI
    {
        npc_worgen_alpha_c1AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 WaypointId, willCastEnrage, tEnrage, CommonWPCount;
        bool Run, Loc1, Loc2, Jump, Combat;

        void Reset()
        {
            Run = Loc1 = Loc2 = Combat = Jump = false;
            WaypointId          = 0;
            tEnrage             = 0;
            willCastEnrage      = urand(0, 1);
        }

        void UpdateAI(uint32 diff)
        {
            if (me->GetPositionX() == -1618.86f && me->GetPositionY() == 1505.68f) // I was spawned in location 1 on NW Rooftop
            {
                Run = true; // Start running across roof
                Loc1 = true;
            }
            else if (me->GetPositionX() == -1562.59f && me->GetPositionY() == 1409.35f) // I was spawned on the North Rooftop
            {
                Run = true; // Start running across roof
                Loc2 = true;
            }

            if (Run && !Jump && !Combat)
            {
                if (Loc1) // If I was spawned in Location 1
                {
                    if (WaypointId < 2)
                        me->GetMotionMaster()->MovePoint(WaypointId,NW_WAYPOINT_LOC1[WaypointId].X, NW_WAYPOINT_LOC1[WaypointId].Y, NW_WAYPOINT_LOC1[WaypointId].Z);
                }
                else if (Loc2)// If I was spawned in Location 2
                {
                    if (WaypointId < 2)
                        me->GetMotionMaster()->MovePoint(WaypointId,N_WAYPOINT_LOC[WaypointId].X, N_WAYPOINT_LOC[WaypointId].Y, N_WAYPOINT_LOC[WaypointId].Z);
                }
            }

            if (!Run && Jump && !Combat) // After Jump
            {
                if (me->GetPositionZ() == PLATFORM_Z) // Check that we made it to the platform
                {
                    me->GetMotionMaster()->Clear(); // Stop Movement
                    // Set our new home position so we don't try and run back to the rooftop on reset
                    me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                    Combat = true; // Start Combat
                    Jump = false; // We have already Jumped
                }
            }

            if (Combat && !Run && !Jump) // Our Combat AI
            {
                if (Player* player = me->SelectNearestPlayer(40.0f)) // Try to attack nearest player 1st (Blizz-Like)
                    AttackStart(player);
                else
                    AttackStart(me->FindNearestCreature(NPC_LORD_DARIUS_CROWLEY_C1, 40.0f)); // Attack Darius 2nd - After that, doesn't matter

                if (!UpdateVictim())
                    return;

                if (tEnrage <= diff) // Our Enrage trigger
                {
                    if (me->GetHealthPct() <= 30 && willCastEnrage)
                    {
                        me->MonsterTextEmote(-106, ObjectGuid::Empty);
                        DoCast(me, SPELL_ENRAGE, false);
                        tEnrage = CD_ENRAGE;
                    }
                }
                else
                    tEnrage -= diff;

                DoMeleeAttackIfReady();
            }
        }

        void MovementInform(uint32 Type, uint32 PointId) override
        {
            if (Type != POINT_MOTION_TYPE)
                return;

            if (Loc1)
            {
                CommonWPCount = sizeof(NW_WAYPOINT_LOC1)/sizeof(Waypoint); // Count our waypoints
            }
            else if (Loc2)
            {
                CommonWPCount = sizeof(N_WAYPOINT_LOC)/sizeof(Waypoint); // Count our waypoints
            }

            WaypointId = PointId+1; // Increase to next waypoint

            if (WaypointId >= CommonWPCount) // If we have reached the last waypoint
            {
                if (Loc1)
                {
                    me->GetMotionMaster()->MoveJump(-1668.52f + irand(-3, 3), 1439.69f + irand(-3, 3), PLATFORM_Z, 0.0f, 20.0f, 22.0f);
                    Loc1 = false;
                }
                else if (Loc2)
                {
                    me->GetMotionMaster()->MoveJump(-1660.17f + irand(-3, 3), 1429.55f + irand(-3, 3), PLATFORM_Z, 0.0f, 22.0f, 20.0f);
                    Loc2 = false;
                }

                Run = false; // Stop running - Regardless of spawn location
                Jump = true; // Time to Jump - Regardless of spawn location
            }
        }
    };
};

/*######
## npc_worgen_alpha_c2
######*/

class npc_worgen_alpha_c2 : public CreatureScript
{
public:
    npc_worgen_alpha_c2() : CreatureScript("npc_worgen_alpha_c2") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_worgen_alpha_c2AI (creature);
    }

    struct npc_worgen_alpha_c2AI : public ScriptedAI
    {
        npc_worgen_alpha_c2AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 WaypointId, willCastEnrage, tEnrage, CommonWPCount;
        bool Run, Jump, Combat;

        void Reset() override
        {
            Run = Combat= Jump = false;
            WaypointId          = 0;
            tEnrage             = 0;
            willCastEnrage      = urand(0, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->GetPositionX() == -1732.81f && me->GetPositionY() == 1526.34f) // I was just spawned
            {
                Run = true; // Start running across roof
            }

            if (Run && !Jump && !Combat)
            {
                if (WaypointId < 2)
                    me->GetMotionMaster()->MovePoint(WaypointId,SW_WAYPOINT_LOC1[WaypointId].X, SW_WAYPOINT_LOC1[WaypointId].Y, SW_WAYPOINT_LOC1[WaypointId].Z);
            }

            if (!Run && Jump && !Combat) // After Jump
            {
                if (me->GetPositionZ() == PLATFORM_Z) // Check that we made it to the platform
                {
                    me->GetMotionMaster()->Clear(); // Stop Movement
                    // Set our new home position so we don't try and run back to the rooftop on reset
                    me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                    Combat = true; // Start Combat
                    Jump = false; // We have already Jumped
                }
            }

            if (Combat && !Run && !Jump) // Our Combat AI
            {
                if (Player* player = me->SelectNearestPlayer(40.0f)) // Try to attack nearest player 1st (Blizz-Like)
                    AttackStart(player);
                else
                    AttackStart(me->FindNearestCreature(NPC_LORD_DARIUS_CROWLEY_C1, 40.0f)); // Attack Darius 2nd - After that, doesn't matter

                if (!UpdateVictim())
                    return;

                if (tEnrage <= diff) // Our Enrage trigger
                {
                    if (me->GetHealthPct() <= 30 && willCastEnrage)
                    {
                        me->MonsterTextEmote(-106, ObjectGuid::Empty);
                        DoCast(me, SPELL_ENRAGE, false);
                        tEnrage = CD_ENRAGE;
                    }
                }
                else
                    tEnrage -= diff;

                DoMeleeAttackIfReady();
            }
        }

        void MovementInform(uint32 Type, uint32 PointId) override
        {
            if (Type != POINT_MOTION_TYPE)
                return;

            CommonWPCount = sizeof(SW_WAYPOINT_LOC1)/sizeof(Waypoint); // Count our waypoints

            WaypointId = PointId + 1; // Increase to next waypoint

            if (WaypointId >= CommonWPCount) // If we have reached the last waypoint
            {
                me->GetMotionMaster()->MoveJump(-1685.52f + irand(-3, 3), 1458.48f + irand(-3, 3), PLATFORM_Z, 0.0f, 20.0f, 22.0f);
                Run = false; // Stop running
                Jump = true; // Time to Jump
            }
        }
    };
};

/* QUEST - 14154 - By The Skin of His Teeth - END */

/* QUEST - 14159 - The Rebel Lord's Arsenal - START */
// Also Phase shift from Phase 2 to Phase 4

/*######
## npc_josiah_avery_trigger
######*/

// The bite: Josiah turns into a worgen, bites the player and throws him back, then Lorna Crowley shoots him dead.
class npc_josiah_avery_trigger : public CreatureScript
{
public:
    npc_josiah_avery_trigger() : CreatureScript("npc_josiah_avery_trigger") {}

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_josiah_avery_triggerAI (creature);
    }

    struct npc_josiah_avery_triggerAI : public ScriptedAI
    {
        npc_josiah_avery_triggerAI(Creature* creature) : ScriptedAI(creature) {}

        uint8 Phase = 0;
        uint32 tEvent = 0;
        ObjectGuid PlayerGUID;
        ObjectGuid WorgenGUID;

        void Reset() override
        {
            me->SetReactState(REACT_PASSIVE);
        }

        // set by Josiah when the quest is turned in
        void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
        {
            PlayerGUID = guid;
            Phase = 0;
            tEvent = 0;
        }

        void UpdateAI(uint32 diff) override
        {
            if (PlayerGUID.IsEmpty())
                return;

            if (tEvent > diff)
            {
                tEvent -= diff;
                return;
            }

            Player* player = ObjectAccessor::GetPlayer(*me, PlayerGUID);
            Creature* worgen = WorgenGUID.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, WorgenGUID);
            if (!player)
            {
                if (worgen)
                    worgen->DespawnOrUnsummon();
                me->DespawnOrUnsummon();
                PlayerGUID.Clear();
                return;
            }

            switch (Phase++)
            {
                case 0: // Josiah turns into a worgen where he stood, bites and throws the player back toward the stairs
                    if (TempSummon* summon = me->SummonCreature(NPC_JOSIAH_AVERY_P4, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetAngle(player), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000))
                    {
                        WorgenGUID = summon->GetGUID();
                        summon->SetReactState(REACT_PASSIVE);
                        summon->CastSpell(player, 69873, true); // cosmetic attack
                    }
                    player->GetMotionMaster()->MoveJump(-1791.94f, 1427.29f, 12.4584f, 0.0f, 22.0f, 8.0f);
                    tEvent = 1000;
                    break;
                case 1:
                    Talk(0, PlayerGUID); // You've been bitten by a worgen.
                    tEvent = 1000;
                    break;
                case 2: // Lorna Crowley shoots him
                    if (worgen)
                        if (Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY_P4, 60.0f, true))
                        {
                            lorna->SetFacingToObject(worgen);
                            lorna->CastSpell(worgen, SPELL_SHOOT, true);
                        }
                    tEvent = 400;
                    break;
                case 3: // he falls and stays on the ground
                    if (worgen)
                    {
                        worgen->CastSpell(worgen, SPELL_GET_SHOT, true);
                        worgen->Kill(worgen);
                    }
                    tEvent = 3000;
                    break;
                default: // Lorna back to her post
                    if (Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY_P4, 60.0f, true))
                        lorna->SetFacingTo(lorna->GetHomePosition().GetOrientation());
                    PlayerGUID.Clear();
                    me->DespawnOrUnsummon(1000);
                    break;
            }
        }
    };
};

/*######
## npc_josiah_avery_p2
######*/

class npc_josiah_avery_p2 : public CreatureScript
{
public:
    npc_josiah_avery_p2() : CreatureScript("npc_josiah_avery_p2") {}

    bool OnQuestReward(Player* player, Creature* creature, Quest const* quest, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() == QUEST_THE_REBEL_LORDS_ARSENAL)
        {
            creature->AI()->Talk(SAY_JOSIAH_AVERY_TRANSFORM, player->GetGUID());
            creature->AddAura(SPELL_WORGEN_BITE, player);
            player->RemoveAura(SPELL_PHASE_QUEST_2);

            // the scene plays in phase 4, where the player now is
            creature->SetPhaseMask(4, false);
            if (TempSummon* trigger = creature->SummonCreature(NPC_JOSIAH_AVERY_TRIGGER, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), creature->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 30000))
                trigger->AI()->SetGUID(player->GetGUID());
            creature->SetPhaseMask(2, false);
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_josiah_avery_p2AI (creature);
    }

    // Cowers in the cellar and cries out once to each player who comes down.
    struct npc_josiah_avery_p2AI : public ScriptedAI
    {
        npc_josiah_avery_p2AI(Creature* creature) : ScriptedAI(creature) {}

        GuidSet heard;

        void MoveInLineOfSight(Unit* who) override
        {
            ScriptedAI::MoveInLineOfSight(who);

            if (!who || !who->IsPlayer() || heard.count(who->GetGUID()) || !me->IsWithinDistInMap(who, 10.0f))
                return;

            heard.insert(who->GetGUID());
            Talk(SAY_JOSIAH_AVERY_HANDS, who->GetGUID());
        }

        void UpdateAI(uint32 /*diff*/) override { }
    };
};

/* QUEST - 14159 - The Rebel Lord's Arsenal - END */

/* QUEST - 14204 - FROM THE SHADOWS - START */

/*######
## npc_lorna_crowley_p4
######*/

class npc_lorna_crowley_p4 : public CreatureScript
{
public:
    npc_lorna_crowley_p4() : CreatureScript("npc_lorna_crowley_p4") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_FROM_THE_SHADOWS)
        {
            player->CastSpell(player, SPELL_SUMMON_GILNEAN_MASTIFF);
            creature->AI()->Talk(SAY_LORNA_CROWLEY_P4);
        }
        return true;
    }
};


/*######
## npc_lorna_crowley
######*/

// The Hungry Ettin Q14416
class npc_lorna_crowley : public CreatureScript
{
public:
    npc_lorna_crowley() : CreatureScript("npc_lorna_crowley") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_lorna_crowleyAI(creature);
    }

    struct npc_lorna_crowleyAI : public ScriptedAI
    {
        npc_lorna_crowleyAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}

        void MoveInLineOfSight(Unit* who) override
        {
            if (!who)
                return;

            Vehicle *pVehicle = who->GetVehicleKit();
            if (!pVehicle)
                return;

            if (!me->IsWithinDistInMap(who, 5.0f))
                return;

            Unit* rider = pVehicle->GetPassenger(0);
            if (!rider)
                return;

            if (Player* player = rider->ToPlayer())
            {
                player->KilledMonsterCredit(NPC_MOUNTAICE_HOURCE_CREDIT, ObjectGuid::Empty);
                player->ExitVehicle();
                who->ToCreature()->ForcedDespawn(100);
            }
        }
    };
};

/*######
# npc_gilnean_mastiff
######*/

class npc_gilnean_mastiff : public CreatureScript
{
public:
    npc_gilnean_mastiff() : CreatureScript("npc_gilnean_mastiff") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_gilnean_mastiffAI(creature);
    }

    struct npc_gilnean_mastiffAI : public ScriptedAI
    {
        npc_gilnean_mastiffAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override
        {
            me->InitCharmInfo();
            me->GetCharmInfo()->InitEmptyActionBar(false);
            me->GetCharmInfo()->SetActionBar(0, SPELL_ATTACK_LURKER, ACT_PASSIVE);
            me->SetReactState(REACT_DEFENSIVE);
            me->GetCharmInfo()->SetIsFollowing(true);
        }

        void UpdateAI(uint32 /*diff*/) override
        {
            if (me->GetOwner())
            {
                Player* player = me->GetOwner()->ToPlayer();
                if (!player)
                    return;

                if (player->GetQuestStatus(QUEST_FROM_THE_SHADOWS) == QUEST_STATUS_REWARDED)
                {
                    me->DespawnOrUnsummon(1);
                }

                if (!UpdateVictim())
                {
                    me->GetCharmInfo()->SetIsFollowing(true);
                    me->SetReactState(REACT_DEFENSIVE);
                    return;
                }

                DoMeleeAttackIfReady();
            }
            else
            {
                if (!UpdateVictim())
                    return;

                DoMeleeAttackIfReady();
            }
        }

        void SpellHitTarget(Unit* Mastiff, SpellInfo const* cSpell) override
        {
            if (cSpell->Id == SPELL_ATTACK_LURKER)
            {
                Mastiff->RemoveAura(SPELL_SHADOWSTALKER_STEALTH);
                Mastiff->AddThreat(me, 1.0f);
                me->AddThreat(Mastiff, 1.0f);
                me->AI()->AttackStart(Mastiff);
            }
        }

        void JustDied(Unit* /*killer*/) override // Otherwise, player is stuck with pet corpse they cannot remove from world
        {
            me->DespawnOrUnsummon(1);
        }

        void KilledUnit(Unit* /*victim*/) override
        {
            Reset();
        }
    };
};

/*######
## npc_bloodfang_lurker
######*/

class npc_bloodfang_lurker : public CreatureScript
{
public:
    npc_bloodfang_lurker() : CreatureScript("npc_bloodfang_lurker") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_bloodfang_lurkerAI (creature);
    }

    struct npc_bloodfang_lurkerAI : public ScriptedAI
    {
        npc_bloodfang_lurkerAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tEnrage, tSeek;
        bool willCastEnrage;

        void Reset() override
        {
            tEnrage           = 0;
            willCastEnrage    = urand(0, 1);
            tSeek             = urand(5000, 10000);
            DoCast(me, SPELL_SHADOWSTALKER_STEALTH);
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSeek <= diff)
            {
                if ((me->IsAlive()) && (!me->isInCombat() && (me->GetDistance2d(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()) <= 2.0f)))
                {
                    if (Player* player = me->SelectNearestPlayer(2.0f))
                    {
                        if (!player->isInCombat())
                        {
                            me->AI()->AttackStart(player);
                            tSeek = urand(5000, 10000);
                        }
                    }
                }
            }
            else
                tSeek -= diff;

            if (!UpdateVictim())
                return;

            if (tEnrage <= diff && willCastEnrage && me->GetHealthPct() <= 30)
            {
                me->MonsterTextEmote(-106, ObjectGuid::Empty);
                DoCast(me, SPELL_ENRAGE, false);
                tEnrage = CD_ENRAGE;
            }
            else
                tEnrage -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

/* QUEST - 14204 - FROM THE SHADOWS - END */

/*######
## npc_king_genn_greymane_p4
######*/

class npc_king_genn_greymane_p4 : public CreatureScript
{
public:
    npc_king_genn_greymane_p4() : CreatureScript("npc_king_genn_greymane_p4") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest)
    {
        if (quest->GetQuestId() == QUEST_SAVE_KRENNAN_ARANAS)
        {
            player->CastSpell(player, 68221);
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_king_genn_greymane_p4AI (creature);
    }

    struct npc_king_genn_greymane_p4AI : public ScriptedAI
    {
        npc_king_genn_greymane_p4AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSummon, tSay;
        bool EventActive, RunOnce;

        void Reset() override
        {
            tSay    = urand(10000, 20000);
            tSummon = urand(3000, 5000); // How often we spawn
        }

        void SummonNextWave()
        {
            switch (urand (1,4))
            {
                case (1):
                    for (uint8 i = 0; i < 5; ++i)
                        me->SummonCreature(NPC_BLOODFANG_RIPPER_P4, -1781.173f + irand(-15, 15), 1372.90f + irand(-15, 15), 19.7803f, urand(0, 6), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 15000);
                    break;
                case (2):
                    for (uint8 i = 0; i < 5; ++i)
                        me->SummonCreature(NPC_BLOODFANG_RIPPER_P4, -1756.30f + irand(-15, 15), 1380.61f + irand(-15, 15), 19.7652f, urand(0, 6), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 15000);
                    break;
                case (3):
                    for (uint8 i = 0; i < 5; ++i)
                        me->SummonCreature(NPC_BLOODFANG_RIPPER_P4, -1739.84f + irand(-15, 15), 1384.87f + irand(-15, 15), 19.841f, urand(0, 6), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 15000);
                    break;
                case (4):
                    for (uint8 i = 0; i < 5; ++i)
                        me->SummonCreature(NPC_BLOODFANG_RIPPER_P4, -1781.173f + irand(-15, 15), 1372.90f + irand(-15, 15), 19.7803f, urand(0, 6), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 15000);
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSay <= diff) // Time for next spawn wave
            {
                Talk(SAY_KING_GENN_GREYMANE_P4);
                tSay = urand(10000, 20000);
            }
            else
                tSay -= diff;

            if (tSummon <= diff) // Time for next spawn wave
            {
                SummonNextWave(); // Activate next spawn wave
                tSummon = urand(3000, 5000); // Reset our spawn timer
            }
            else
                tSummon -= diff;
        }

        void JustSummoned(Creature* summoned) override
        {
            summoned->GetDefaultMovementType();
            summoned->SetReactState(REACT_AGGRESSIVE);
        }
    };
};

/*######
## npc_gilneas_city_guard_p8
######*/

class npc_gilneas_city_guard_p8 : public CreatureScript
{
public:
    npc_gilneas_city_guard_p8() : CreatureScript("npc_gilneas_city_guard_p8") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_gilneas_city_guard_p8AI (creature);
    }

    struct npc_gilneas_city_guard_p8AI : public ScriptedAI
    {
        npc_gilneas_city_guard_p8AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tYell, SayChance, WillSay;

        void Reset() override
        {
            WillSay     = urand(0,100);
            SayChance   = 10;
            tYell       = urand(10000, 20000);
        }

        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (who->GetEntry() == NPC_AFFLICTED_GILNEAN_P8 && me->GetHealthPct() <= AI_MIN_HP)
            {
                damage = 0;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if(tYell <= diff)
            {
                if (WillSay <= SayChance)
                {
                    Talk(SAY_GILNEAS_CITY_GUARD_P8);
                    tYell = urand(10000, 20000);
                }
            }
            else
                tYell -= diff;

            if (!UpdateVictim())
                return;
            else
                DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_afflicted_gilnean_p8
######*/

class npc_afflicted_gilnean_p8 : public CreatureScript
{
public:
    npc_afflicted_gilnean_p8() : CreatureScript("npc_afflicted_gilnean_p8") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_afflicted_gilnean_p8AI (creature);
    }

    struct npc_afflicted_gilnean_p8AI : public ScriptedAI
    {
        npc_afflicted_gilnean_p8AI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tEnrage, tSeek;
        bool willCastEnrage;

        void Reset() override
        {
            tEnrage           = 0;
            willCastEnrage    = urand(0, 1);
            tSeek             = 100; // On initial loading, we should find our target rather quickly
        }

        void DamageTaken(Unit* who, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            if (who->IsPlayer())
            {
                me->getThreatManager().resetAllAggro();
                who->AddThreat(me, 1.0f);
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->isPet())
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(who, 1.0f);
                me->AI()->AttackStart(who);
            }
            else if (who->GetEntry() == NPC_GILNEAS_CITY_GUARD_P8)
            {
                if (damage >= me->GetHealth())
                {
                    damage = 0;
                    me->SetHealth(me->GetMaxHealth() * .85);
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (tSeek <= diff)
            {
                if ((me->IsAlive()) && (!me->isInCombat() && (me->GetDistance2d(me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()) <= 1.0f)))
                    if (Creature* enemy = me->FindNearestCreature(NPC_GILNEAS_CITY_GUARD_P8, 5.0f, true))
                        me->AI()->AttackStart(enemy);
                tSeek = urand(1000, 2000);
            }
            else
                tSeek -= diff;

            if (!UpdateVictim())
                return;

            if (tEnrage <= diff && willCastEnrage && me->GetHealthPct() <= 30)
            {
                me->MonsterTextEmote(-106, ObjectGuid::Empty);
                DoCast(me, SPELL_ENRAGE, false);
                tEnrage = CD_ENRAGE;
            }
            else
                tEnrage -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_lord_darius_crowley_c2
######*/
class npc_lord_darius_crowley_c2: public CreatureScript
{
public:
    npc_lord_darius_crowley_c2() : CreatureScript("npc_lord_darius_crowley_c2") {}

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        //for (int i = 0; i < 30; i++)
        //    player->KilledMonsterCredit(35582, 0);

        //player->TeleportTo(638, -1533.76f, 1582.44f, 26.54f, 4.05f);
        player->CastSpell(player, 67766, true);
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareGossipMenu(creature, 0 ,true);
        if (player->GetQuestStatus(QUEST_SACRIFICES) == QUEST_STATUS_INCOMPLETE)
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "Start event!", GOSSIP_SENDER_MAIN, 100);
        player->SendPreparedGossip(creature);

        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        if (action == 100)
        {
            player->CLOSE_GOSSIP_MENU();
            player->CastSpell(player, 67766, true);
        }

        return true;
    }
};

/*######
## npc_lord_darius_crowley_c3
######*/

class npc_lord_darius_crowley_c3 : public CreatureScript
{
public:
    npc_lord_darius_crowley_c3() : CreatureScript("npc_lord_darius_crowley_c3") {}

    // The turn-in of Last Stand (its SmartAI plays the movie, removes the bite and casts Last Stand Complete). The quest is
    // already complete when it is handed in, so this is the reward hook, not the completion one.
    bool OnQuestReward(Player* player, Creature* /*creature*/, Quest const* quest, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() == QUEST_LAST_STAND)
        {
            player->RemoveAurasDueToSpell(72870);
            // he wakes up held in the stocks, already a worgen: form, stun and pose are set now, before the movie and the
            // teleport (Greymane keeps them on afterwards)
            if (!player->HasAuraType(SPELL_AURA_WORGEN_ALTERED_FORM))
                player->CastCustomSpell(SPELL_WORGEN_ALTERED_FORM, SPELLVALUE_BASE_POINT0, 0, player, true);
            player->AddAura(SPELL_STOCKS_STUN, player);
            player->AddAura(SPELL_STOCKS_POSE, player);
            WorldLocation loc(654, -1818.4f, 2294.25f, 42.2135f, 3.14f);
            player->SetHomebind(loc, 4786);
        }
        return false;
    }
};

/*######
## npc_king_genn_greymane_c2
######*/

class npc_king_genn_greymane_c2 : public CreatureScript
{
public:
    npc_king_genn_greymane_c2() : CreatureScript("npc_king_genn_greymane_c2") {}

    // Last Chance at Humanity completes itself: its reward window is the only step, so the worgen is freed here.
    bool OnQuestReward(Player* player, Creature* /*creature*/, Quest const* quest, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_LAST_CHANCE_AT_HUMANITY)
            return false;

        // the reward spell (68639) is cast by Greymane while the worgen is still invisible in the stocks and can miss him:
        // its potion blackout is cast here. He stays in the stocks while the screen is black, and is freed in the next
        // phase before it clears.
        if (!player->HasAura(SPELL_POTION_BLACKOUT))
            player->CastSpell(player, SPELL_POTION_BLACKOUT, true);

        player->AddDelayedEvent(5000, [player]() -> void
        {
            player->RemoveAurasDueToSpell(68630);
            player->RemoveAurasDueToSpell(SPELL_STOCKS_STUN);
            player->RemoveAurasDueToSpell(SPELL_STOCKS_POSE);
            player->RemoveAurasDueToSpell(76642);
            player->RemoveAurasDueToSpell(67789);
            player->CastSpell(player, 68481, true);
        });
        return false;
    }

    // Last Chance at Humanity (14375): the worgen wakes up in the Duskhaven stocks. Krennan will not give up on him, Godfrey
    // wants to put him down, and Greymane settles it and offers the potion, then the player is freed.
    struct npc_king_genn_greymane_c2AI : public ScriptedAI
    {
        npc_king_genn_greymane_c2AI(Creature* creature) : ScriptedAI(creature) { }

        EventMap events;
        ObjectGuid playerGuid;
        std::unordered_map<ObjectGuid, time_t> lastScene;
        std::unordered_map<ObjectGuid, time_t> arrival;
        uint32 seekTimer = 1000;

        // Back from the movie: the worgen is held in the stocks, in worgen form, unable to move.
        void PutInStocks(Player* player)
        {
            // here the worgen look is the altered form; base points 0: already a worgen, no transformation shown
            bool const worgen = player->HasAuraType(SPELL_AURA_WORGEN_ALTERED_FORM);
            bool const stun = player->HasAura(SPELL_STOCKS_STUN), pose = player->HasAura(SPELL_STOCKS_POSE);
            if (worgen && stun && pose)
                return;

            if (!worgen)
                player->CastCustomSpell(SPELL_WORGEN_ALTERED_FORM, SPELLVALUE_BASE_POINT0, 0, player, true);
            if (!stun)
                player->AddAura(SPELL_STOCKS_STUN, player);
            if (!pose)
                player->AddAura(SPELL_STOCKS_POSE, player);
        }

        Player* GetScenePlayer() const
        {
            Player* player = ObjectAccessor::GetPlayer(*me, playerGuid);
            if (!player || !player->IsInWorld() || player->GetDistance(me) > 30.0f || player->GetQuestStatus(QUEST_LAST_CHANCE_AT_HUMANITY) == QUEST_STATUS_REWARDED)
                return nullptr;
            return player;
        }

        void TalkTo(uint32 entry, uint8 group, Player* player)
        {
            if (entry == me->GetEntry())
                Talk(group, player->GetGUID());
            else if (Creature* actor = me->FindNearestCreature(entry, 20.0f))
                actor->AI()->Talk(group, player->GetGUID());
        }

        void UpdateAI(uint32 diff) override
        {
            if (seekTimer <= diff)
            {
                seekTimer = 1000;

                // every second, whoever is held in the stocks stays held, scene running or not
                std::list<Player*> players;
                me->GetPlayerListInGrid(players, 10.0f);
                time_t const now = GameTime::GetGameTime();
                for (Player* player : players)
                {
                    if (!player->GetQuestRewardStatus(QUEST_LAST_STAND) || player->GetQuestStatus(QUEST_LAST_CHANCE_AT_HUMANITY) != QUEST_STATUS_NONE)
                        continue;

                    PutInStocks(player);
                    if (!playerGuid.IsEmpty())
                        continue;

                    // the scene waits for the end of the movie, ninety seconds at most
                    time_t& arrived = arrival.emplace(player->GetGUID(), now).first->second;
                    if (player->isWatchingMovie() && now < arrived + 90)
                        continue;

                    // the scene plays once; afterwards only the potion is offered again, every twenty seconds, until taken
                    auto itr = lastScene.find(player->GetGUID());
                    if (itr != lastScene.end())
                    {
                        if (now >= itr->second + 20)
                        {
                            itr->second = now;
                            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(QUEST_LAST_CHANCE_AT_HUMANITY))
                                player->PlayerTalkClass->SendQuestGiverOfferReward(quest, me->GetGUID(), true);
                        }
                        continue;
                    }

                    lastScene[player->GetGUID()] = now;
                    playerGuid = player->GetGUID();
                    events.ScheduleEvent(1, 2000);
                }
            }
            else
                seekTimer -= diff;

            if (playerGuid.IsEmpty())
                return;

            events.Update(diff);
            while (uint32 eventId = events.ExecuteEvent())
            {
                Player* player = GetScenePlayer();
                if (!player)
                {
                    events.Reset();
                    playerGuid.Clear();
                    return;
                }

                switch (eventId)
                {
                    case 1: TalkTo(NPC_KRENNAN_ARANAS_STOCKS, 0, player); events.ScheduleEvent(2, 9000); break;
                    case 2: TalkTo(NPC_LORD_GODFREY_STOCKS, 0, player); events.ScheduleEvent(3, 8000); break;
                    case 3: Talk(0, player->GetGUID()); events.ScheduleEvent(4, 11000); break;   // Godfrey has no answer
                    case 4: Talk(1, player->GetGUID()); events.ScheduleEvent(5, 6000); break;
                    case 5:
                        // the quest is never taken from Greymane: held in the stocks, the worgen is handed the potion
                        if (Quest const* quest = sQuestDataStore->GetQuestTemplate(QUEST_LAST_CHANCE_AT_HUMANITY))
                            player->PlayerTalkClass->SendQuestGiverOfferReward(quest, me->GetGUID(), true);
                        playerGuid.Clear();
                        break;
                    default:
                        break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_king_genn_greymane_c2AI(creature);
    }
};

/*######
## npc_greymane_horse
######*/

class npc_greymane_horse : public CreatureScript
{
public:
    npc_greymane_horse() : CreatureScript("npc_greymane_horse") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_greymane_horseAI (creature);
    }

    struct npc_greymane_horseAI : public npc_escortAI
    {
        npc_greymane_horseAI(Creature* creature) : npc_escortAI(creature) {}

        uint32 krennansay;
        bool PlayerOn, KrennanOn;

        void AttackStart(Unit* /*who*/) {}
        void EnterCombat(Unit* /*who*/) {}
        void EnterEvadeMode() {}

        void Reset()override
        {
             krennansay     = 500;//Check every 500ms initially
             PlayerOn       = false;
             KrennanOn      = false;
        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (Player* player = who->ToPlayer())
            {
                if (apply)
                {
                    PlayerOn = true;
                    Start(false, true, who->GetGUID());
                }
                else // off the horse, at the end or halfway: the player moves on his own again
                    player->SetClientControl(player, true);
            }
            else if (who->IsUnit())
            {
                KrennanOn = true;
                SetEscortPaused(false);
            }
        }

        void WaypointReached(uint32 i) override
        {
            Player* player = GetPlayerForEscort();

            switch(i)
            {
                case 5:
                    Talk(SAY_GREYMANE_HORSE, player->GetGUID());
                    me->GetMotionMaster()->MoveJump(-1679.089f, 1348.42f, 15.31f, 0.0f, 25.0f, 15.0f);
                    if (me->GetVehicleKit()->HasEmptySeat(1))
                    {
                        SetEscortPaused(true);
                        break;
                    }
                    break;
                case 12:
                    if (player)
                        player->ExitVehicle();
                    break;
            }
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (Player* player = GetPlayerForEscort())
               player->FailQuest(QUEST_SAVE_KRENNAN_ARANAS);
        }

        void OnCharmed(bool /*apply*/)
        {
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            if (PlayerOn)
            {
                if (player->GetVehicleBase() == me)
                    player->SetClientControl(me, 0);
                PlayerOn = false;
            }

            if (KrennanOn) // Do Not yell for help after krennan is on
                return;

            if (krennansay <=diff)
            {
                if (Creature* krennan = me->FindNearestCreature(NPC_KRENNAN_ARANAS_TREE, 70.0f, true))
                {
                    krennan->AI()->Talk(SAY_NPC_KRENNAN_ARANAS_TREE, player->GetGUID());
                    krennansay = urand(4000,7000);//Repeat every 4 to 7 seconds
                }
            }
            else
                krennansay -= diff;
        }
    };
};

/*######
## npc_krennan_aranas_c2
######*/

class npc_krennan_aranas_c2 : public CreatureScript
{
public:
    npc_krennan_aranas_c2() : CreatureScript("npc_krennan_aranas_c2") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_krennan_aranas_c2AI(creature);
    }

    struct npc_krennan_aranas_c2AI : public ScriptedAI
    {
        npc_krennan_aranas_c2AI(Creature* creature) : ScriptedAI(creature) {}

        bool Say, Move, Cast, KrennanDead;
        uint32 SayTimer;

        void AttackStart(Unit* /*who*/) {}
        void EnterCombat(Unit* /*who*/) {}
        void EnterEvadeMode() {}

        void Reset() override
        {
            Say             = false;
            Move            = true;
            Cast            = true;
            KrennanDead     = false;
            SayTimer        = 500;
            me->SetFlightMovement(CreatureFlightMovementType::DisableGravity);    // summoned up in the tree: no drop before the leap onto the horse
        }

        void UpdateAI(uint32 diff) override
        {
            if (Creature* krennan = me->FindNearestCreature(NPC_KRENNAN_ARANAS_TREE, 50.0f))
            {
                if (!KrennanDead)
                {
                    krennan->ForcedDespawn(0);
                    KrennanDead = true;
                }
            }

            if (Creature* horse = me->FindNearestCreature(NPC_GREYMANE_HORSE_P4, 20.0f))//Jump onto horse in seat 2
            {
                if (Cast)
                    DoCast(horse, 84275, true);

                if (me->HasAura(84275))
                    Cast = false;
            }

            if (!me->HasAura(84275) && Move)
            {
                me->NearTeleportTo(KRENNAN_END_X, KRENNAN_END_Y, KRENNAN_END_Z, KRENNAN_END_O);
                me->SetFlightMovement(CreatureFlightMovementType::None); // off the horse seat: walk, not hang in the air
                Say = true;
                Move = false;
                SayTimer = 500;
            }

            if (Say && SayTimer <= diff)
            {
                Talk(SAY_KRENNAN_C2);
                me->ForcedDespawn(6000);
                Say = false;
            }
            else
                SayTimer -= diff;
        }
    };
};

/*######
## npc_commandeered_cannon
######*/

class npc_commandeered_cannon : public CreatureScript
{
public:
    npc_commandeered_cannon() : CreatureScript("npc_commandeered_cannon") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_commandeered_cannonAI (creature);
    }

    struct npc_commandeered_cannonAI : public ScriptedAI
    {
        npc_commandeered_cannonAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tEvent;
        uint8 Count, Phase;
        bool EventStart;

        void Reset() override
        {
            tEvent          = 1400;
            Phase           = 0;
            Count           = 0;
            EventStart      = false;
            me->SetReactState(REACT_PASSIVE);   // a fixed gun: it only fires its volley
            me->SetControlled(true, UNIT_STATE_ROOT);
        }

        void AttackStart(Unit* /*who*/) override { }
        void MoveInLineOfSight(Unit* /*who*/) override { }

        void UpdateAI(uint32 diff) override
        {
            if (!EventStart)
                return;

            if (Count > 2)
            {
                Reset();
                return;
            }

            if (tEvent <= diff)
            {
                switch (Phase)
                {
                case (0):
                    for (uint8 i = 0; i < 12; ++i)
                        me->SummonCreature(NPC_BLOODFANG_WORGEN, -1757.65f + irand(-6, 6), 1384.01f + irand(-6, 6), 19.872f, urand(0, 6), TEMPSUMMON_TIMED_DESPAWN, 5000);

                    tEvent = 400;
                    Phase++;
                    break;

                case (1):
                    if (Creature* Worgen = me->FindNearestCreature(NPC_BLOODFANG_WORGEN, 50.0f, true))
                    {
                        me->CastSpell(Worgen, SPELL_CANNON_FIRE, true);
                        tEvent = 1700;
                        Phase = 0;
                        Count++;
                    }
                    break;
                }
            } else
                tEvent -= diff;
        }

        void JustSummoned(Creature* summon) override
        {
            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
        }
    };
};

/*######
## npc_gilneas_city_guard_cannons
## Gilneas City Guards 35504 holding the line by the commandeered cannons: they fight the worgen that reach their
## post and never run after the ones further off, nor after the worgen blown up by the cannon volley.
######*/

class npc_gilneas_city_guard_cannons : public CreatureScript
{
public:
    npc_gilneas_city_guard_cannons() : CreatureScript("npc_gilneas_city_guard_cannons") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_gilneas_city_guard_cannonsAI(creature);
    }

    struct npc_gilneas_city_guard_cannonsAI : public ScriptedAI
    {
        npc_gilneas_city_guard_cannonsAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY1H);
        }

        void JustReachedHome() override
        {
            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY1H);
        }

        bool IsFarFromPost(Unit* who) const
        {
            if (who->IsPlayer() || who->isPet())
                return false;
            return who->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL) || who->GetDistance(me->GetHomePosition()) > 10.0f;
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (me->isInCombat() || !who->IsCreature() || !me->IsValidAttackTarget(who) || IsFarFromPost(who))
                return;
            if (me->GetDistance(who) < 8.0f)
                AttackStart(who);
        }

        void AttackStart(Unit* who) override
        {
            if (who && IsFarFromPost(who))
                return;
            ScriptedAI::AttackStart(who);
        }

        void UpdateAI(uint32 /*diff*/) override
        {
            if (!UpdateVictim())
                return;

            if (IsFarFromPost(me->getVictim()))
            {
                EnterEvadeMode();
                return;
            }

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_forsaken_catapult_duskhaven (36283)
## During the invasion the Forsaken Machinist seated in each catapult keeps throwing fiery boulders into the fields; the
## players near an impact feel the ground shake. Once he is killed the catapult can be boarded (Two By Sea), until another
## machinist takes over.
######*/

enum ForsakenCatapultDuskhaven
{
    NPC_FORSAKEN_CATAPULT_DUSKHAVEN = 36283,
    NPC_FORSAKEN_MACHINIST          = 36292,
    NPC_CATAPULT_IMPACT_TRIGGER     = 36198,   // Generic Trigger LAB - Multiphase (Ground)
    SPELL_CATAPULT_FIERY_BOULDER    = 68591,
    SPELL_IMPACT_CAMERA_SHAKE       = 149052,  // General - Camera Shake: Large Explosion - Only Seen By Caster
    SPELL_LAUNCH_NO_FALL_DAMAGE     = 66251,
    SEAT_CATAPULT_BUCKET            = 1,
};

// the bucket, from the position of the catapult (vehicle_attachment_offset)
static float constexpr CatapultBucketX = -1.2f;
static float constexpr CatapultBucketZ = 5.93f;

class npc_forsaken_catapult_duskhaven : public CreatureScript
{
public:
    npc_forsaken_catapult_duskhaven() : CreatureScript("npc_forsaken_catapult_duskhaven") { }

    struct npc_forsaken_catapult_duskhavenAI : public VehicleAI
    {
        npc_forsaken_catapult_duskhavenAI(Creature* creature) : VehicleAI(creature) { }

        uint32 fireTimer = urand(3000, 12000);
        uint32 newMachinistTimer = 60000;
        ObjectGuid machinistGuid;
        ObjectGuid impactGuid;
        bool leftBucket = false;

        ObjectGuid GetGUID(int32 /*id*/) override { return impactGuid; }

        void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
        {
            newMachinistTimer = 60000;
            leftBucket = !apply && seatId == SEAT_CATAPULT_BUCKET;
            if (passenger->GetEntry() != NPC_FORSAKEN_MACHINIST)
                return;

            // the machinist has to be killed before the catapult can be taken
            machinistGuid = apply ? passenger->GetGUID() : ObjectGuid::Empty;
            if (apply)
                me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            else
                me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        }

        // a player thrown by the catapult leaves from the bucket, not from the ground
        void CalcExitVehiclePos(Position& pos) override
        {
            if (!leftBucket)
                return;

            leftBucket = false;
            pos.m_positionX += std::cos(me->GetOrientation()) * CatapultBucketX;
            pos.m_positionY += std::sin(me->GetOrientation()) * CatapultBucketX;
            pos.m_positionZ += CatapultBucketZ;
        }

        bool IsEmpty() const
        {
            if (Vehicle* vehicle = me->GetVehicleKit())
                for (auto const& seat : vehicle->Seats)
                    if (!seat.second.Passenger.Guid.IsEmpty())
                        return false;
            return true;
        }

        void Fire()
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 100.0f);
            if (players.empty())
                return;

            float const angle = me->GetOrientation() + frand(-0.3f, 0.3f);
            float const dist = frand(30.0f, 60.0f);
            float x = me->GetPositionX() + dist * std::cos(angle);
            float y = me->GetPositionY() + dist * std::sin(angle);
            float z = me->GetPositionZ();
            me->UpdateGroundPositionZ(x, y, z);

            if (TempSummon* impact = me->SummonCreature(NPC_CATAPULT_IMPACT_TRIGGER, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 10000))
            {
                impactGuid = impact->GetGUID();
                me->CastSpell(impact, SPELL_CATAPULT_FIERY_BOULDER, true);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            VehicleAI::UpdateAI(diff);

            if (!me->IsAlive())
                return;

            if (Creature* machinist = ObjectAccessor::GetCreature(*me, machinistGuid))
            {
                if (fireTimer > diff)
                {
                    fireTimer -= diff;
                    return;
                }
                fireTimer = urand(10000, 16000);

                if (machinist->IsAlive())
                    Fire();
                return;
            }

            if (!IsEmpty())
                return;

            if (newMachinistTimer > diff)
            {
                newMachinistTimer -= diff;
                return;
            }
            newMachinistTimer = 60000;

            // a player may have driven or turned it
            Position const home = me->GetHomePosition();
            if (me->GetExactDist(&home) > 0.5f || std::fabs(me->GetOrientation() - home.GetOrientation()) > 0.05f)
                me->NearTeleportTo(home);

            if (Vehicle* vehicle = me->GetVehicleKit())
                vehicle->InstallAllAccessories(true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_forsaken_catapult_duskhavenAI(creature);
    }
};

/*######
## npc_forsaken_machinist_duskhaven (36292)
## Busy at the controls of his catapult, he never fights; the first blow of a player kills him.
######*/

class npc_forsaken_machinist_duskhaven : public CreatureScript
{
public:
    npc_forsaken_machinist_duskhaven() : CreatureScript("npc_forsaken_machinist_duskhaven") { }

    struct npc_forsaken_machinist_duskhavenAI : public NullCreatureAI
    {
        npc_forsaken_machinist_duskhavenAI(Creature* creature) : NullCreatureAI(creature)
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
        {
            // twice his health as the attacker sees it: a rounding of the level scaling must not leave him alive
            if (damage && attacker && attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
                damage = std::max(damage, uint32(me->GetHealth(attacker) * 2 + 1));
        }

        void UpdateAI(uint32 /*diff*/) override
        {
            // a blow that missed
            if (me->isInCombat())
            {
                me->DeleteThreatList();
                me->CombatStop(true);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_forsaken_machinist_duskhavenAI(creature);
    }
};

// Launch (68659): the player is moved into the bucket of the catapult (96114), then thrown at the aimed point.
class spell_gilneas_catapult_launch : public SpellScriptLoader
{
public:
    spell_gilneas_catapult_launch() : SpellScriptLoader("spell_gilneas_catapult_launch") { }

    class spell_gilneas_catapult_launch_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_gilneas_catapult_launch_SpellScript);

        void HandlePassenger(SpellEffIndex /*effIndex*/)
        {
            Player* player = GetHitPlayer();
            WorldLocation const* dest = GetExplTargetDest();
            if (!player || !dest)
                return;

            Position const target = dest->GetPosition();
            player->AddDelayedEvent(1500, [player, target]() -> void
            {
                // left the catapult in the meantime
                Unit* catapult = player->GetVehicleBase();
                if (!player->IsAlive() || !catapult || catapult->GetEntry() != NPC_FORSAKEN_CATAPULT_DUSKHAVEN)
                    return;

                player->AddAura(SPELL_LAUNCH_NO_FALL_DAMAGE, player);
                player->ExitVehicle();

                // thrown at 45 degrees: the flight lasts sqrt(2 * distance / gravity)
                float const dist = std::max(player->GetExactDist(&target), 5.0f);
                float const time = std::sqrt(2.0f * dist / float(Movement::gravity));
                player->GetMotionMaster()->MoveJump(target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), 0.0f, dist / time, float(Movement::gravity) * time / 2.0f);
            });
        }

        void Register() override
        {
            OnEffectHitTarget += SpellEffectFn(spell_gilneas_catapult_launch_SpellScript::HandlePassenger, EFFECT_1, SPELL_EFFECT_FORCE_CAST);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_gilneas_catapult_launch_SpellScript();
    }
};

// Fiery Boulder (68591): only the impact point chosen by the catapult is hit; the players near it feel the impact.
class spell_gilneas_catapult_fiery_boulder : public SpellScriptLoader
{
public:
    spell_gilneas_catapult_fiery_boulder() : SpellScriptLoader("spell_gilneas_catapult_fiery_boulder") { }

    class spell_gilneas_catapult_fiery_boulder_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_gilneas_catapult_fiery_boulder_SpellScript);

        void FilterTargets(std::list<WorldObject*>& targets)
        {
            Creature* catapult = GetCaster() ? GetCaster()->ToCreature() : nullptr;
            ObjectGuid const impact = catapult && catapult->IsAIEnabled ? catapult->AI()->GetGUID(0) : ObjectGuid::Empty;
            targets.remove_if([impact](WorldObject* target) { return target->GetGUID() != impact; });
        }

        void HandleImpact(SpellEffIndex /*effIndex*/)
        {
            Unit* impact = GetHitUnit();
            if (!impact)
                return;

            std::list<Player*> players;
            impact->GetPlayerListInGrid(players, 12.0f);
            for (Player* player : players)
                player->CastSpell(player, SPELL_IMPACT_CAMERA_SHAKE, true);
        }

        void Register() override
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_gilneas_catapult_fiery_boulder_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
            OnEffectHitTarget += SpellEffectFn(spell_gilneas_catapult_fiery_boulder_SpellScript::HandleImpact, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_gilneas_catapult_fiery_boulder_SpellScript();
    }
};

/*######
## npc_lord_godfrey_p4_8
######*/

class npc_lord_godfrey_p4_8 : public CreatureScript
{
public:
    npc_lord_godfrey_p4_8() : CreatureScript("npc_lord_godfrey_p4_8") { }

    bool OnQuestReward(Player* player, Creature* godfrey, Quest const* quest, uint32 opt)
    {
        if (quest->GetQuestId() == QUEST_SAVE_KRENNAN_ARANAS)
        {
            godfrey->AI()->Talk(SAY_LORD_GODFREY_P4);
            player->RemoveAurasDueToSpell(SPELL_WORGEN_BITE);
            godfrey->AddAura(SPELL_INFECTED_BITE, player);
            player->CastSpell(player, SPELL_GILNEAS_CANNON_CAMERA);
            player->SaveToDB();
            if (Creature* cannon = GetClosestCreatureWithEntry(godfrey, NPC_COMMANDEERED_CANNON, 50.0f))
            {
                CAST_AI(npc_commandeered_cannon::npc_commandeered_cannonAI, cannon->AI())->EventStart = true; // Start Event
            }
        }
        return true;
    }
};

// Keg Placed - 68555
class spell_keg_placed : public SpellScriptLoader
{
    public:
        spell_keg_placed() : SpellScriptLoader("spell_keg_placed") {}

        class spell_keg_placed_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_keg_placed_AuraScript);

            uint32 tick, tickcount;

            void HandleEffectApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
            {
                tick = urand(1, 4);
                tickcount = 0;
            }

            void HandlePeriodic(AuraEffect const* /*aurEff*/)
            {
                PreventDefaultAction();
                if (Unit* caster = GetCaster())
                {
                    if (tickcount > tick)
                    {
                        if (caster->GetTypeId() != TYPEID_PLAYER)
                            return;

                        caster->ToPlayer()->KilledMonsterCredit(36233, ObjectGuid::Empty);
                        if (Unit* target = GetTarget())
                            target->Kill(target);
                    }
                    tickcount++;
                }
            }

            void Register() override
            {
                OnEffectApply += AuraEffectApplyFn(spell_keg_placed_AuraScript::HandleEffectApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
                OnEffectPeriodic += AuraEffectPeriodicFn(spell_keg_placed_AuraScript::HandlePeriodic, EFFECT_0, SPELL_AURA_DUMMY);
            }
        };

        AuraScript* GetAuraScript() const
        {
            return new spell_keg_placed_AuraScript();
        }
};

/*######
## npc_crowley_horse
######*/

class npc_crowley_horse : public CreatureScript
{
public:
    npc_crowley_horse() : CreatureScript("npc_crowley_horse") {}

    struct npc_crowley_horseAI : public npc_escortAI
    {
        npc_crowley_horseAI(Creature* creature) : npc_escortAI(creature) {}

        bool CrowleyOn;
        bool CrowleySpawn;
        bool Run;

        void AttackStart(Unit* /*who*/) override {}
        void EnterCombat(Unit* /*who*/) override {}
        void EnterEvadeMode() override {}

        void Reset() override
        {
            CrowleyOn = false;
            CrowleySpawn = false;
            Run = false;
        }

        void DamageTaken(Unit* pWho, uint32 &uiDamage, DamageEffectType /*dmgType*/) override
        {
            if (me->GetHealthPct() <= 30)
                uiDamage = 0;
        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (Player* player = who->ToPlayer())
            {
                if (apply)
                    Start(false, true, who->GetGUID());
                else // off the horse, at the end or halfway: the player moves on his own again and can be attacked
                {
                    player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    player->SetClientControl(player, true);
                }
            }
        }

        void WaypointReached(uint32 i)
        {
            Vehicle *pVehicle = me->GetVehicleKit();
            Player* player = GetPlayerForEscort();
            Creature* crowley = (Creature*)pVehicle->GetPassenger(1);
            if (!pVehicle || !player || !crowley)
                return;

            switch (i)
            {
                case 1:
                    player->SetClientControl(me, 0);
                    crowley->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    me->GetMotionMaster()->MoveJump(-1714.02f, 1666.37f, 20.57f, 0.0f, 25.0f, 15.0f);
                    break;
                case 4:
                    crowley->AI()->Talk(SAY_CROWLEY_HORSE_1);
                    break;
                case 10:
                    me->GetMotionMaster()->MoveJump(-1571.32f, 1710.58f, 20.49f, 0.0f, 25.0f, 15.0f);
                    break;
                case 11:
                    crowley->AI()->Talk(SAY_CROWLEY_HORSE_2);
                    break;
                case 16:
                    crowley->AI()->Talk(SAY_CROWLEY_HORSE_2);
                    break;
                case 20:
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    me->getThreatManager().resetAllAggro();
                    player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    player->getThreatManager().resetAllAggro();
                    break;
                case 21:
                    player->ExitVehicle();
                    break;
            }
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (Player* player = GetPlayerForEscort())
               player->FailQuest(QUEST_SACRIFICES);
        }

        void OnCharmed(bool /*apply*/) override {}

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);

            if (!CrowleySpawn)
            {
                DoCast(SPELL_SUMMON_CROWLEY);

                if (Creature* crowley = me->FindNearestCreature(NPC_DARIUS_CROWLEY, 5, true))
                    CrowleySpawn = true;
            }

            if (CrowleySpawn && !CrowleyOn)
            {
                Creature* crowley = me->FindNearestCreature(NPC_DARIUS_CROWLEY, 5, true);
                crowley->CastSpell(me, SPELL_RIDE_HORSE, true); //Mount Crowley in seat 1
                CrowleyOn = true;
            }

            if (!Run)
            {
                me->SetSpeed(MOVE_RUN, CROWLEY_SPEED);
                Run = true;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_crowley_horseAI (creature);
    }
};

/*######
## npc_bloodfang_stalker_c1
######*/

class npc_bloodfang_stalker_c1 : public CreatureScript
{
public:
    npc_bloodfang_stalker_c1() : CreatureScript("npc_bloodfang_stalker_c1") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_bloodfang_stalker_c1AI (creature);
    }

    struct npc_bloodfang_stalker_c1AI : public ScriptedAI
    {
        npc_bloodfang_stalker_c1AI(Creature* creature) : ScriptedAI(creature) {}

        Player* player;
        uint32 tEnrage;
        uint32 tAnimate;
        uint32 BurningReset;
        bool Miss, willCastEnrage, Burning;

        void Reset() override
        {
            tEnrage    = 0;
            tAnimate   = DELAY_ANIMATE;
            Miss  = false;
            willCastEnrage = urand(0, 1);
            BurningReset = 3000;
            Burning = false;
        }

        void UpdateAI(uint32 diff) override
        {
            if(me->HasAura(SPELL_THROW_TORCH))
            {
                Burning = true;
            }
            else
                Burning = false;

            if (Burning && BurningReset <=diff)//Extra fail-safe in case for some reason the aura fails to automatically remove itself (happened a few times during testing - cause is still unknown at this time)
            {
                me->RemoveAllAuras();
                BurningReset = 5000;
                Burning = false;
            }
            else
                BurningReset -= diff;

            if (!UpdateVictim())
            {
                return;
            }

            if (tEnrage <= diff && willCastEnrage)
            {
                if (me->GetHealthPct() <= 30)
                {
                    me->MonsterTextEmote(-106, ObjectGuid::Empty);
                    DoCast(me, SPELL_ENRAGE);
                    tEnrage = CD_ENRAGE;
                }
            }
            else
                tEnrage -= diff;

            if (me->getVictim()->GetTypeId() == TYPEID_PLAYER)
            {
                Miss = false;
            }
            else if (me->getVictim()->isPet())
            {
                Miss = false;
            }
            else if (me->getVictim()->GetEntry() == NPC_NORTHGATE_REBEL_1)
            {
                if (me->getVictim()->GetHealthPct() < 90)
                    Miss = true;
            }

            if (Miss && tAnimate <= diff)
            {
                //me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACKUNARMED);
                me->PlayDistanceSound(SOUND_WORGEN_ATTACK);
                tAnimate = DELAY_ANIMATE;
            }
            else
                tAnimate -= diff;

            if (!Miss)
            {
                DoMeleeAttackIfReady();
            }
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            Creature* horse = me->FindNearestCreature(NPC_CROWLEY_HORSE, 100, true);
            if (spell->Id == SPELL_THROW_TORCH && horse)
            {
                Burning = true;

                if (auto victim = me->getVictim())
                {
                    if (victim && victim->IsPlayer()) //We should ONLY switch our victim if we currently have the player targeted
                    {
                        me->getThreatManager().resetAllAggro();//We need to aggro on crowley's horse, not the player
                        horse->AddThreat(me, 1.0f);
                        me->AddThreat(horse, 1.0f);
                        me->AI()->AttackStart(horse);
                    }
                }

                if (caster->IsPlayer() && caster->ToPlayer()->GetQuestStatus(QUEST_SACRIFICES) == QUEST_STATUS_INCOMPLETE)
                    caster->ToPlayer()->KilledMonsterCredit(NPC_BLOODFANG_STALKER_CREDIT, ObjectGuid::Empty);
            }
        }
    };
};

/*######
## npc_gilnean_crow
######*/

class npc_gilnean_crow : public CreatureScript
{
public:
    npc_gilnean_crow() : CreatureScript("npc_gilnean_crow") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_gilnean_crowAI (creature);
    }

    struct npc_gilnean_crowAI : public ScriptedAI
    {
        npc_gilnean_crowAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 tSpawn;
        bool Move;

        void Reset() override
        {
            Move            = false;
            tSpawn          = 0;
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->SetPosition(me->GetCreatureData()->posX,me->GetCreatureData()->posY, me->GetCreatureData()->posZ, me->GetCreatureData()->orientation);
        }

        void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_PING_GILNEAN_CROW)
                TakeOff();
        }

        void TakeOff()
        {
            if (Move)
                return;

            me->SetUInt32Value(UNIT_FIELD_EMOTE_STATE , EMOTE_ONESHOT_NONE); // Change our emote state to allow flight
            me->SetStandState(UNIT_STAND_STATE_STAND);  // perched crows sit (creature_template_addon bytes1)
            // The template is a ground creature: without CanFly the path generator snaps every point to the ground
            // and the crow runs along the street instead of flying up.
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            Move = true;

            // One smooth climb away from the player who scared it, bending a little at each point, instead of
            // short random hops that made the crow rise in steps.
            float angle = me->GetOrientation();
            if (Player* player = me->SelectNearestPlayer(15.0f))
                angle = player->GetAngle(me);
            angle += frand(-0.6f, 0.6f);

            float x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();
            Movement::PointsArray path;
            path.emplace_back(x, y, z);
            for (uint8 i = 1; i <= 6; ++i)
            {
                angle += frand(-0.35f, 0.35f);
                float const step = 4.0f + i * 1.5f;
                x += std::cos(angle) * step;
                y += std::sin(angle) * step;
                z += 2.0f + i * 0.8f;
                path.emplace_back(x, y, z);
            }

            Movement::MoveSplineInit init(*me);
            init.MovebyPath(path);
            init.SetSmooth();
            init.SetFly();
            init.SetUncompressed();
            init.SetVelocity(9.0f);
            tSpawn = std::max<int32>(init.Launch(), 500);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!Move)
            {
                // Nothing casts the ping spell (93275) here: the crows scatter when a player comes close
                if (tSpawn <= diff)
                {
                    if (me->SelectNearestPlayer(8.0f))
                        TakeOff();
                    else
                        tSpawn = 500;
                }
                else
                    tSpawn -= diff;
                return;
            }

            // out of sight at the end of the climb: back on its perch at respawn
            if (tSpawn <= diff)
            {
                me->DisappearAndDie();
                me->RemoveCorpse(true);
                Move = false;
                tSpawn = 0;
            }
            else
                tSpawn -= diff;
        }
    };
};

/*
38615 -> 38540 Captured Riding Bat
*/
class npc_captured_riding_bat : public CreatureScript
{
public:
    npc_captured_riding_bat() : CreatureScript("npc_captured_riding_bat") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_captured_riding_batAI (creature);
    }

    struct npc_captured_riding_batAI : public npc_escortAI
    {
        npc_captured_riding_batAI(Creature* creature) : npc_escortAI(creature) {}

        bool PlayerOn;

        void AttackStart(Unit* /*who*/) {}
        void EnterCombat(Unit* /*who*/) {}
        void EnterEvadeMode() {}

        void Reset() override
        {
             PlayerOn       = false;
        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (Player* player = who->ToPlayer())
            {
                if (apply)
                {
                    PlayerOn = true;
                    Start(false, true, who->GetGUID(), NULL, NULL, true);
                }
                else // off the bat, at the end or halfway: the player moves on his own again
                    player->SetClientControl(player, true);
            }
        }

        void WaypointReached(uint32 i) override
        {
            Player* player = GetPlayerForEscort();
            switch (i)
            {
                case 36:
                    // SetClientControl(me, 1) here handed the player control of the bat after the dismount: the
                    // player stood frozen until relog. Give the player back control of himself.
                    if (!player)
                        break;
                    player->ExitVehicle();
                    break;
                default:
                    break;
            }
        }

        void JustDied(Unit* /*killer*/) override {}

        // 24920: vehicle button 72849 "Fly Back" is a bare dummy effect on the bat and did nothing. Skip to the
        // end of the route (points 34-36 over Greymane Court), where the player is set down as usual.
        void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
        {
            if (spell->Id == 72849 && !_flyingBack)
            {
                _flyingBack = true;
                SetNextWaypoint(34, false);
            }
        }

        bool _flyingBack = false;

        void OnCharmed(bool /*apply*/) override {}

        void UpdateAI(uint32 diff)
        {
            npc_escortAI::UpdateAI(diff);

            // the ride is taken over once the player is aboard; without a player there is nobody to take it from
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            if (PlayerOn)
            {
                if (player->GetVehicleBase() == me)
                    player->SetClientControl(me, 0);
                PlayerOn = false;
            }
        }
    };
};

// ---------------------------------------------------------------------------
// Duskhaven / Gilneas after the earthquake. Ported from LoA-Pandaria-Playerbots
// (zone_gilneas.cpp, commit 52b8808) and adapted to this core.
// ---------------------------------------------------------------------------

/*######
## npc_gilneas_children (quest 14368 "Save the Children!")
## Cynthia 36287 / Ashley 36288 / James 36289: spellclick 68597/68598/68596
######*/

enum GilneasChildren
{
    NPC_CHILD_CYNTHIA           = 36287,
    NPC_CHILD_ASHLEY            = 36288,
    NPC_CHILD_JAMES             = 36289,

    SPELL_SAVE_JAMES            = 68596,
    SPELL_SAVE_CYNTHIA          = 68597,
    SPELL_SAVE_ASHLEY           = 68598,

    BCT_PLAYER_SAY_CYNTHIA      = 36329, // "It's not safe here. Go to the Allens' basement."
    BCT_PLAYER_SAY_ASHLEY       = 36331, // "Join the others inside the basement next door. Hurry!"
    BCT_PLAYER_SAY_JAMES        = 36328, // "Your mother's in the basement next door. Get to her now!"

    GO_DOOR_TO_THE_BASEMENT     = 196411,
    SAY_CHILD_TO_PLAYER         = 0,

    EVENT_CHILD_TALK            = 1,
    EVENT_CHILD_RUN,
    EVENT_CHILD_DOOR,
    EVENT_CHILD_BASEMENT,
    EVENT_CHILD_CRY
};

G3D::Vector3 const ChildJamesPath[] =
{
    { -1925.925f, 2539.177f, 1.392833f }, { -1913.658f, 2545.986f, 1.465530f }, { -1904.371f, 2552.793f, 1.132485f },
    { -1900.970f, 2550.849f, 0.714445f }, { -1886.869f, 2540.282f, 1.706371f }, { -1882.740f, 2543.942f, 1.628683f }
};

G3D::Vector3 const ChildCynthiaPath[] =
{
    { -1947.965f, 2518.669f, 1.826697f }, { -1923.351f, 2521.842f, 1.586985f }, { -1917.198f, 2520.494f, 2.297501f },
    { -1890.082f, 2519.952f, 1.425827f }, { -1886.869f, 2540.282f, 1.706371f }, { -1882.740f, 2543.942f, 1.628683f }
};

G3D::Vector3 const ChildAshleyPath[] =
{
    { -1928.024f, 2558.467f, 12.733648f }, { -1928.249f, 2553.930f, 12.734390f }, { -1923.982f, 2552.114f, 12.736046f },
    { -1919.302f, 2563.295f, 3.579522f },  { -1930.442f, 2562.146f, 3.579824f },  { -1941.160f, 2566.119f, 1.392157f },
    { -1940.852f, 2543.049f, 1.392157f },  { -1919.505f, 2543.274f, 1.392157f },  { -1913.658f, 2545.986f, 1.465530f },
    { -1904.371f, 2552.793f, 1.132485f },  { -1900.970f, 2550.849f, 0.714445f },  { -1886.869f, 2540.282f, 1.706371f },
    { -1882.740f, 2543.942f, 1.628683f }
};

G3D::Vector3 const ChildBasementPath[] =
{
    { -1879.062f, 2546.959f, -0.130342f }, { -1873.855f, 2550.904f, -5.898719f }, { -1868.590f, 2536.521f, -6.365717f }
};

// Spline through `points`, starting from the unit's current position
// (MoveSplineInit overwrites the first vertex). Returns the spline duration in ms.
template <size_t N>
static uint32 GilneasMoveSpline(Unit* unit, G3D::Vector3 const (&points)[N], bool walk = false, bool fly = false, bool smooth = true)
{
    Movement::PointsArray path;
    path.reserve(N + 1);
    path.emplace_back(unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ());
    path.insert(path.end(), std::begin(points), std::end(points));

    Movement::MoveSplineInit init(*unit);
    init.MovebyPath(path);
    // Compressed paths are sent as packed deltas from the middle point (about +-256 yd): the long Endgame flights
    // overflowed them and the client flew its own garbage path (under the cliffs) and crashed on the way.
    init.SetUncompressed();
    if (smooth)
        init.SetSmooth();
    init.SetWalk(walk);
    if (fly)
        init.SetFly();
    return std::max<uint32>(uint32(init.Launch()), 1);
}

struct npc_gilneas_children : public ScriptedAI
{
    npc_gilneas_children(Creature* creature) : ScriptedAI(creature) { }

    EventMap events;
    ObjectGuid playerGUID;
    bool activated = false;

    uint32 GetSaveSpell() const
    {
        switch (me->GetEntry())
        {
            case NPC_CHILD_CYNTHIA: return SPELL_SAVE_CYNTHIA;
            case NPC_CHILD_ASHLEY:  return SPELL_SAVE_ASHLEY;
            default:                return SPELL_SAVE_JAMES;
        }
    }

    uint32 GetPlayerText() const
    {
        switch (me->GetEntry())
        {
            case NPC_CHILD_CYNTHIA: return BCT_PLAYER_SAY_CYNTHIA;
            case NPC_CHILD_ASHLEY:  return BCT_PLAYER_SAY_ASHLEY;
            default:                return BCT_PLAYER_SAY_JAMES;
        }
    }

    void Reset() override
    {
        events.Reset();
        playerGUID.Clear();
        activated = false;
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);

        if (me->GetEntry() == NPC_CHILD_CYNTHIA)
            events.ScheduleEvent(EVENT_CHILD_CRY, 1000);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (activated || spell->Id != GetSaveSpell())
            return;

        Player* player = caster->ToPlayer();
        if (!player)
            return;

        activated = true;
        playerGUID = player->GetGUID();

        if (BroadcastTextEntry const* bct = sBroadcastTextStore.LookupEntry(GetPlayerText()))
            player->Say(DB2Manager::GetBroadcastTextValue(bct, player->GetSession()->GetSessionDbLocaleIndex(), player->getGender()), LANG_UNIVERSAL);

        player->KilledMonsterCredit(me->GetEntry());
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        events.ScheduleEvent(EVENT_CHILD_TALK, 3500);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHILD_TALK:
                    events.CancelEvent(EVENT_CHILD_CRY);
                    Talk(SAY_CHILD_TO_PLAYER, playerGUID);
                    events.ScheduleEvent(EVENT_CHILD_RUN, 5000);
                    break;
                case EVENT_CHILD_RUN:
                {
                    uint32 duration = 0;
                    switch (me->GetEntry())
                    {
                        case NPC_CHILD_JAMES: duration = GilneasMoveSpline(me, ChildJamesPath); break;
                        case NPC_CHILD_CYNTHIA: duration = GilneasMoveSpline(me, ChildCynthiaPath); break;
                        case NPC_CHILD_ASHLEY: duration = GilneasMoveSpline(me, ChildAshleyPath); break;
                        default: return;
                    }
                    events.ScheduleEvent(EVENT_CHILD_DOOR, duration);
                    break;
                }
                case EVENT_CHILD_DOOR:
                    // The basement door is optional: run on even when it is not spawned.
                    if (GameObject* door = me->FindNearestGameObject(GO_DOOR_TO_THE_BASEMENT, 10.0f))
                        if (door->GetGoState() == GO_STATE_READY)
                        {
                            door->UseDoorOrButton();
                            events.ScheduleEvent(EVENT_CHILD_BASEMENT, 2000);
                            break;
                        }
                    events.ScheduleEvent(EVENT_CHILD_BASEMENT, 1);
                    break;
                case EVENT_CHILD_BASEMENT:
                    me->DespawnOrUnsummon(GilneasMoveSpline(me, ChildBasementPath));
                    break;
                case EVENT_CHILD_CRY:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
                    events.ScheduleEvent(EVENT_CHILD_CRY, urand(1000, 1500));
                    break;
            }
        }
    }
};

/*######
## npc_drowning_watchman (quest 14395 "Gasping for Breath")
## Spellclick 68735 puts the watchman on the player's shoulder; standing ashore with him gives credit 36450.
######*/

enum GaspingForBreath
{
    NPC_DROWNING_WATCHMAN_CREDIT    = 36450,
    SPELL_RESCUE_DROWNING_WATCHMAN  = 68735,
    SPELL_DROWNING                  = 68730,
    SPELL_WATCHMAN_RIDE_VEHICLE     = 46598,
    SAY_WATCHMAN_SAVED_FIRST        = 0, // groups 0..2, one line each
    SAY_WATCHMAN_SAVED_LAST         = 2
};

struct npc_drowning_watchman : public ScriptedAI
{
    npc_drowning_watchman(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        _carrierGuid.Clear();
        _carriedMs = 0;
        _saved = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);

        // The spawns stand up to 26 yd deep without the Drowning aura, so they look like healthy NPCs on the sea
        // floor; in retail they struggle at the surface. Lift them to just below the water level and drown them.
        _scheduler.Schedule(Milliseconds(500), [this](TaskContext /*context*/)
        {
            if (!_carrierGuid.IsEmpty())
                return;

            LiquidData liquid;
            ZLiquidStatus status = me->GetMap()->getLiquidStatus(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), MAP_ALL_LIQUIDS, &liquid);
            if ((status & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)) && me->GetPositionZ() < liquid.level - 1.5f)
                me->NearTeleportTo(me->GetPositionX(), me->GetPositionY(), liquid.level - 1.5f, me->GetOrientation());

            me->SetSwim(true);
            if (!me->HasAura(SPELL_DROWNING))
                me->CastSpell(me, SPELL_DROWNING, true);
        });
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_RESCUE_DROWNING_WATCHMAN || !caster || caster->GetTypeId() != TYPEID_PLAYER || !_carrierGuid.IsEmpty())
            return;

        _carrierGuid = caster->GetGUID();
        _carriedMs = 0;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);

        // The clicker's vehicle kit comes from the same cast: board as soon as it is there. He keeps drowning until he is
        // on the player's shoulder, otherwise he stands upright in the water first.
        _scheduler.Schedule(Milliseconds(1), [this](TaskContext context)
        {
            Player* carrier = ObjectAccessor::GetPlayer(*me, _carrierGuid);
            if (!carrier)
                return; // CheckShore sends him back

            if (me->GetVehicleBase() == carrier)
            {
                me->RemoveAurasDueToSpell(SPELL_DROWNING);
                return;
            }

            if (carrier->GetVehicleKit() && !carrier->HasAura(SPELL_WATCHMAN_RIDE_VEHICLE, me->GetGUID()))
                me->EnterVehicle(carrier);

            context.Repeat(Milliseconds(100));
        });

        _scheduler.Schedule(Seconds(1), [this](TaskContext context)
        {
            CheckShore();
            if (!_saved && !_carrierGuid.IsEmpty())
                context.Repeat(Seconds(1));
        });
    }

    // The land has sunk for the player (terrain of map 655), but the server still has the land of map 654 where he swims:
    // IsInWater() is false there. The sea level is 0.
    static bool IsAshore(Player const* carrier)
    {
        return carrier->GetPositionZ() > 0.2f && !carrier->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING) && !carrier->IsFalling();
    }

    void CheckShore()
    {
        _carriedMs += 1000;
        Player* carrier = ObjectAccessor::GetPlayer(*me, _carrierGuid);

        // Dropped (carrier gone, dismounted, rescue aura expired): back into the water.
        if (!carrier || !carrier->IsAlive() || me->GetVehicleBase() != carrier || !carrier->HasAura(SPELL_RESCUE_DROWNING_WATCHMAN))
        {
            if (_carriedMs < 2000 && carrier && carrier->HasAura(SPELL_RESCUE_DROWNING_WATCHMAN))
                return; // still boarding
            if (carrier)
                carrier->RemoveAurasDueToSpell(SPELL_RESCUE_DROWNING_WATCHMAN);
            if (me->GetVehicleBase())
                me->ExitVehicle();
            _carrierGuid.Clear();
            me->DespawnOrUnsummon(1000);
            return;
        }

        if (_carriedMs >= 2000 && IsAshore(carrier))
        {
            _saved = true;
            carrier->KilledMonsterCredit(NPC_DROWNING_WATCHMAN_CREDIT);
            Talk(uint8(urand(SAY_WATCHMAN_SAVED_FIRST, SAY_WATCHMAN_SAVED_LAST)), carrier->GetGUID());
            me->ExitVehicle();
            carrier->RemoveAurasDueToSpell(SPELL_RESCUE_DROWNING_WATCHMAN);
            _carrierGuid.Clear();
            me->DespawnOrUnsummon(4000);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _carrierGuid;
    uint32 _carriedMs = 0;
    bool _saved = false;
};

/*######
## Quest 14401 "Grandma's Cat": clicking Chance 36459 brings Lucius the Cruel 36461. He cannot be attacked until he has
## knelt down and taken the cat. Grandma Wahl comes to its rescue as a worgen (36462), then runs off before anyone recognizes her. The cat is looted from Lucius.
######*/

enum GrandmasCat
{
    QUEST_GRANDMAS_CAT          = 14401,
    NPC_LUCIUS_THE_CRUEL        = 36461,
    NPC_GRANDMA_WAHL_WORGEN     = 36462,
    SAY_LUCIUS_TAKES_THE_CAT    = 0,
    YELL_GRANDMA_MY_KITTY       = 0,
    POINT_GRANDMA_GONE          = 1,
    POINT_LUCIUS_AT_THE_CAT     = 2,
    ACTION_GRANDMA_LEAVES       = 1
};

static Position const LuciusBesideTheCat = { -2105.18f, 2333.69f, 7.35f, 0.0f };   // in front of the rock
static Position const GrandmaWahlHouse = { -2121.36f, 2420.81f, 0.0f, 0.0f };

struct npc_lucius_the_cruel : public ScriptedAI
{
    npc_lucius_the_cruel(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _catGuid = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetWalk(false);

        me->GetMotionMaster()->MovePoint(POINT_LUCIUS_AT_THE_CAT, LuciusBesideTheCat);
        // should the way be blocked
        _scheduler.Schedule(Seconds(6), [this](TaskContext /*context*/) { TakeTheCat(); });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_LUCIUS_AT_THE_CAT)
            TakeTheCat();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _scheduler.Schedule(Seconds(3), [this](TaskContext /*context*/)
        {
            // she comes from her house
            Position const pos = me->GetFirstCollisionPosition(15.0f, me->GetAngle(&GrandmaWahlHouse) - me->GetOrientation());
            if (Creature* grandma = me->SummonCreature(NPC_GRANDMA_WAHL_WORGEN, pos, TEMPSUMMON_TIMED_DESPAWN, 90000))
                _grandmaGuid = grandma->GetGUID();
        });
    }

    // her blows are only for show (1 to 3), the kill and the loot stay the player's
    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (!attacker || attacker->GetEntry() != NPC_GRANDMA_WAHL_WORGEN)
            return;

        damage = std::min<uint32>(damage, urand(1, 3));
        if (damage >= me->GetHealth())
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        SendGrandmaAway();
    }

    void EnterEvadeMode() override
    {
        SendGrandmaAway();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (_catTaken && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    Player* FindRescuer() const
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 40.0f);
        Player* nearest = nullptr;
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(QUEST_GRANDMAS_CAT) == QUEST_STATUS_INCOMPLETE)
                if (!nearest || me->GetDistance(player) < me->GetDistance(nearest))
                    nearest = player;
        return nearest;
    }

    void TakeTheCat()
    {
        if (_takingTheCat)
            return;
        _takingTheCat = true;

        if (Creature* cat = ObjectAccessor::GetCreature(*me, _catGuid))
            me->SetFacingToObject(cat);

        // the line makes him kneel down
        Player* player = FindRescuer();
        Talk(SAY_LUCIUS_TAKES_THE_CAT, player ? player->GetGUID() : ObjectGuid::Empty);
        _scheduler.Schedule(Seconds(2), [this](TaskContext /*context*/)
        {
            if (Creature* cat = ObjectAccessor::GetCreature(*me, _catGuid))
                cat->DespawnOrUnsummon();
        });
        _scheduler.Schedule(Seconds(4), [this](TaskContext /*context*/)
        {
            _catTaken = true;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            me->SetReactState(REACT_AGGRESSIVE);
            if (Player* player = FindRescuer())
                AttackStart(player);
            else
                me->DespawnOrUnsummon();
        });
    }

    void SendGrandmaAway()
    {
        _scheduler.CancelAll();
        if (Creature* grandma = ObjectAccessor::GetCreature(*me, _grandmaGuid))
            if (grandma->IsAIEnabled)
                grandma->AI()->DoAction(ACTION_GRANDMA_LEAVES);
        _grandmaGuid.Clear();
    }

    TaskScheduler _scheduler;
    ObjectGuid _catGuid;
    ObjectGuid _grandmaGuid;
    bool _takingTheCat = false;
    bool _catTaken = false;
};

struct npc_grandma_wahl_worgen : public ScriptedAI
{
    npc_grandma_wahl_worgen(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Talk(YELL_GRANDMA_MY_KITTY);
        AttackStart(summoner);
    }

    // nobody else is her business
    void MoveInLineOfSight(Unit* /*who*/) override { }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (damage >= me->GetHealth())
            damage = 0;
    }

    void DoAction(int32 const action) override
    {
        if (action != ACTION_GRANDMA_LEAVES || _leaving)
            return;

        _leaving = true;
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->DeleteThreatList();
        me->CombatStop(true);
        _scheduler.Schedule(Seconds(2), [this](TaskContext /*context*/)
        {
            me->SetWalk(false);
            Position const pos = me->GetFirstCollisionPosition(15.0f, me->GetAngle(&GrandmaWahlHouse) - me->GetOrientation());
            me->GetMotionMaster()->MovePoint(POINT_GRANDMA_GONE, pos);
            me->DespawnOrUnsummon(6000);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_GRANDMA_GONE)
            me->DespawnOrUnsummon();
    }

    void EnterEvadeMode() override
    {
        DoAction(ACTION_GRANDMA_LEAVES);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (!_leaving && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
    bool _leaving = false;
};

/*######
## Quest 24438 "Exodus": the stagecoach from Greymane Manor to Stormglen Village.
## Talking to the Stagecoach Carriage 44928 (quest complete) summons a Stagecoach Harness 43336 that carries
## a carriage 44928 (seat 2); the carriage seats the player (seat 1) and the harness follows the waypoints 43336 in one curve.
## The stagecoach that waits at the manor is hidden from the traveller, who would see it stay behind his own.
######*/

enum Exodus
{
    QUEST_EXODUS                = 24438,
    NPC_STAGECOACH_HARNESS      = 38755,
    NPC_HARNESS_SUMMONED        = 43336,
    GO_EXODUS_FIRST_GATE        = 196401,
    GO_EXODUS_KINGS_GATE        = 196412,
    SEAT_CARRIAGE_IN_HARNESS    = 2,
    SEAT_PLAYER_IN_CARRIAGE     = 1,
    SEAT_LORNA_IN_CARRIAGE      = 6,
    EVENT_BOARD_HARNESS_OWNER   = 1,
    POINT_EXODUS_END            = 1,
    NPC_OGRE_AMBUSHER           = 38762,
    SPELL_OGRE_THROW_BOULDER    = 72768
};

Position const ExodusKingsGatePos   = { -1872.92f, 2073.58f, 89.15f, 0.0f };
Position const ExodusAmbushPos      = { -2061.07f, 1905.41f, 73.95f, 0.0f };
// where the boulders of the Ogre Ambushers land, on both sides of the road
Position const ExodusBoulderPos[] =
{
    { -2089.52f, 1865.84f, 46.58f, 0.0f },
    { -2098.61f, 1871.36f, 48.59f, 0.0f },
    { -2104.57f, 1871.93f, 46.45f, 0.0f },
    { -2108.03f, 1864.36f, 42.98f, 0.0f },
    { -2103.84f, 1856.61f, 42.04f, 0.0f },
    { -2100.35f, 1852.44f, 41.78f, 0.0f },
    { -2128.10f, 1823.16f, 25.65f, 0.0f },
    { -2146.15f, 1814.78f, 19.12f, 0.0f },
    { -2192.87f, 1808.41f, 12.55f, 0.0f }
};

Position const ExodusStopPos        = { -2217.77f, 1809.60f, 11.78f, 0.0f };

// a vehicle and everyone aboard, down to the passengers of the passengers
static void SetStagecoachHiddenFor(Unit* unit, ObjectGuid const& playerGuid, bool hide)
{
    if (hide)
        unit->AddToHideList(playerGuid);
    else
        unit->RemoveFromHideList(playerGuid);

    if (Player* player = ObjectAccessor::GetPlayer(*unit, playerGuid))
        player->UpdateVisibilityOf(unit);

    if (Vehicle* kit = unit->GetVehicleKit())
        for (int8 seat = 0; seat < MAX_VEHICLE_SEATS; ++seat)
            if (Unit* passenger = kit->GetPassenger(seat))
                SetStagecoachHiddenFor(passenger, playerGuid, hide);
}

class npc_stagecoach_carriage_exodus : public CreatureScript
{
public:
    npc_stagecoach_carriage_exodus() : CreatureScript("npc_stagecoach_carriage_exodus") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (player->GetQuestStatus(QUEST_EXODUS) != QUEST_STATUS_COMPLETE || player->GetVehicleBase())
            return true;

        if (Creature* harness = player->FindNearestCreature(NPC_STAGECOACH_HARNESS, 30.0f, true))
            if (player->SummonCreature(NPC_HARNESS_SUMMONED, *harness, TEMPSUMMON_MANUAL_DESPAWN, 600000))
            {
                // back for the next ride once the traveller is far away
                ObjectGuid const playerGuid = player->GetGUID();
                // at the manor the carriage stands behind the harness without being its passenger
                for (Creature* part : { harness, creature })
                {
                    SetStagecoachHiddenFor(part, playerGuid, true);
                    part->AddDelayedEvent(2 * MINUTE * IN_MILLISECONDS, [part, playerGuid]() -> void { SetStagecoachHiddenFor(part, playerGuid, false); });
                }
            }
        return true;
    }

    struct npc_stagecoach_carriage_exodusAI : public ScriptedAI
    {
        npc_stagecoach_carriage_exodusAI(Creature* creature) : ScriptedAI(creature)
        {
            events.ScheduleEvent(EVENT_BOARD_HARNESS_OWNER, 1);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC);
        }

        EventMap events;

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            if (events.ExecuteEvent() != EVENT_BOARD_HARNESS_OWNER)
                return;

            // Only the carriage of a summoned harness takes the player; the one at the manor is static.
            if (Creature* harness = me->GetVehicleCreatureBase())
                if (TempSummon* summon = harness->ToTempSummon())
                    if (Unit* owner = summon->GetSummoner())
                        if (owner->IsAlive() && owner->IsInWorld())
                        {
                            owner->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
                            owner->EnterVehicle(me, SEAT_PLAYER_IN_CARRIAGE);
                        }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_stagecoach_carriage_exodusAI(creature);
    }
};

class npc_stagecoach_harness : public CreatureScript
{
public:
    npc_stagecoach_harness() : CreatureScript("npc_stagecoach_harness") { }

    struct npc_stagecoach_harnessAI : public ScriptedAI
    {
        npc_stagecoach_harnessAI(Creature* creature) : ScriptedAI(creature) { }

        void OnCharmed(bool /*apply*/) override { }

        // The road runs through a Forsaken ambush: the stagecoach does not stop to fight it.
        void MoveInLineOfSight(Unit* /*who*/) override { }
        void AttackStart(Unit* /*who*/) override { }
        void EnterCombat(Unit* /*who*/) override { }
        void EnterEvadeMode() override { }

        void IsSummonedBy(Unit* /*owner*/) override
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC);

            if (GameObject* gate = me->FindNearestGameObject(GO_EXODUS_FIRST_GATE, 80.0f))
                gate->UseDoorOrButton(0, false, me);

            me->SetWalk(false);
            me->SetSpeed(MOVE_RUN, 1.34f, true);

            // the horses, the carriage and the traveller take their seats first
            _scheduler.Schedule(Seconds(1), [this](TaskContext /*context*/) { Ride(); });
        }

        Unit* GetCarriage() const
        {
            return me->GetVehicleKit() ? me->GetVehicleKit()->GetPassenger(SEAT_CARRIAGE_IN_HARNESS) : nullptr;
        }

        Unit* GetCarriagePassenger(int8 seat) const
        {
            Unit* carriage = GetCarriage();
            return carriage && carriage->GetVehicleKit() ? carriage->GetVehicleKit()->GetPassenger(seat) : nullptr;
        }

        void Ride()
        {
            // the first point of a spline is the current position
            Movement::PointsArray points;
            points.push_back(G3D::Vector3(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()));
            if (WPPath* path = sSmartWaypointMgr->GetPath(NPC_HARNESS_SUMMONED))
                // the path is an unordered map: read by point id, from 1
                for (uint32 id = 1; id <= path->size(); ++id)
                {
                    auto node = path->find(id);
                    if (node != path->end() && node->second)
                        points.push_back(G3D::Vector3(node->second->x, node->second->y, node->second->z));
                }

            if (points.size() < 3)
            {
                Finish();
                return;
            }

            Movement::MoveSplineInit init(*me);
            init.MovebyPath(points);
            init.SetSmooth();
            init.SetUncompressed();
            init.SetWalk(false);
            me->GetMotionMaster()->LaunchMoveSpline(std::move(init), POINT_EXODUS_END);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type == EFFECT_MOTION_TYPE && pointId == POINT_EXODUS_END)
                Finish();
        }

        // one of the landing points around the stagecoach and just ahead of it
        Position const* GetBoulderTarget() const
        {
            Position const ahead = me->GetNearPosition(15.0f, 0.0f);
            std::vector<Position const*> around;
            for (Position const& pos : ExodusBoulderPos)
                if (pos.GetExactDist2d(&ahead) < 35.0f)
                    around.push_back(&pos);
            return around.empty() ? nullptr : around[urand(0, around.size() - 1)];
        }

        void Finish()
        {
            if (Unit* player = GetCarriagePassenger(SEAT_PLAYER_IN_CARRIAGE))
                player->ExitVehicle();
            me->DespawnOrUnsummon(1);
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);

            switch (_step)
            {
                case 0:
                    if (me->GetExactDist2d(&ExodusKingsGatePos) > 35.0f)
                        return;
                    if (GameObject* gate = me->FindNearestGameObject(GO_EXODUS_KINGS_GATE, 80.0f))
                        gate->UseDoorOrButton(0, false, me);
                    break;
                case 1:
                    if (me->GetExactDist2d(&ExodusAmbushPos) > 12.0f)
                        return;
                    if (Unit* lorna = GetCarriagePassenger(SEAT_LORNA_IN_CARRIAGE))
                        if (Creature* lornaCreature = lorna->ToCreature())
                            lornaCreature->AI()->Talk(0);
                    _scheduler.Schedule(Milliseconds(500), [this](TaskContext context)
                    {
                        std::list<Creature*> ogres;
                        me->GetCreatureListWithEntryInGrid(ogres, NPC_OGRE_AMBUSHER, 90.0f);
                        // they stop once the stagecoach has left them behind
                        ogres.remove_if([this](Creature* ogre) { return !me->HasInArc(float(M_PI), ogre); });
                        if (ogres.empty())
                            return;

                        for (Creature* ogre : ogres)
                            if (Position const* target = GetBoulderTarget())
                                ogre->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), SPELL_OGRE_THROW_BOULDER, true);

                        context.Repeat(Milliseconds(1200), Milliseconds(1800));
                    });
                    break;
                case 2:
                    if (me->GetExactDist2d(&ExodusStopPos) > 12.0f)
                        return;
                    if (Unit* player = GetCarriagePassenger(SEAT_PLAYER_IN_CARRIAGE))
                        player->ExitVehicle();
                    break;
                default:
                    return;
            }
            ++_step;
        }

    private:
        TaskScheduler _scheduler;
        uint8 _step = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_stagecoach_harnessAI(creature);
    }
};

/*######
## npc_crash_survivor (quest 24468 "Stranded at the Marsh")
## Every Crash Survivor 37067 fights a Swamp Crocolisk 37078 he summons; killing it saves him and he runs
## back to the crash site. Only players kill crocolisks: the survivor deals no damage to creatures and
## does not drop below 50% health to them.
######*/

enum StrandedAtTheMarsh
{
    NPC_SWAMP_CROCOLISK     = 37078,
    SAY_SURVIVOR_SAVED      = 0
};

Position const CrashSurvivorSitePos = { -2149.4f, 1775.73f, 6.31862f, 0.0f };

struct npc_crash_survivor : public ScriptedAI
{
    npc_crash_survivor(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        if (_saved)
            return;

        _scheduler.CancelAll();
        _scheduler.Schedule(Seconds(1), [this](TaskContext context)
        {
            Creature* croc = ObjectAccessor::GetCreature(*me, _crocGuid);
            if (!croc || !croc->IsAlive())
            {
                Position pos = me->GetNearPosition(3.0f, 0.0f);
                pos.SetOrientation(me->GetAngle(&pos) + float(M_PI));
                if (TempSummon* summon = me->SummonCreature(NPC_SWAMP_CROCOLISK, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000))
                {
                    _crocGuid = summon->GetGUID();
                    summon->AI()->AttackStart(me);
                    AttackStart(summon);
                }
            }
            else if (!me->isInCombat())
                AttackStart(croc);

            context.Repeat(Seconds(5));
        });
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (attacker && attacker->GetTypeId() == TYPEID_UNIT && me->HealthBelowPctDamaged(50, damage))
            damage = 0;
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
    {
        if (victim && victim->GetTypeId() == TYPEID_UNIT)
            damage = 0;
    }

    void EnterEvadeMode() override
    {
        // Keep the staged fight going while the crocolisk lives; it may be busy with a player.
        if (!_saved)
            if (Creature* croc = ObjectAccessor::GetCreature(*me, _crocGuid))
                if (croc->IsAlive())
                    return;

        ScriptedAI::EnterEvadeMode();
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (summon->GetGUID() != _crocGuid || _saved)
            return;

        _saved = true;
        _scheduler.CancelAll();
        me->CombatStop(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        Talk(SAY_SURVIVOR_SAVED, killer && killer->IsPlayer() ? killer->GetGUID() : ObjectGuid::Empty);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(1, CrashSurvivorSitePos);

        _scheduler.Schedule(Seconds(7), [this](TaskContext /*context*/)
        {
            // Static spawn: the DB respawn timer brings him back with a new crocolisk.
            _saved = false;
            _crocGuid.Clear();
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            me->SetReactState(REACT_AGGRESSIVE);
            me->DespawnOrUnsummon();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _crocGuid;
    bool _saved = false;
};

/*######
## Quest 24472 "Introductions Are in Order": looting Koroth's Banner 201594 brings Koroth the Hillbreaker 36294
## out of his den, yelling at the thief.
######*/

enum KorothBanner
{
    NPC_KOROTH_THE_HILLBREAKER  = 36294,
    ACTION_START_KOROTH_EVENT   = 1,
    EVENT_KOROTH_SAY_2          = 1,
    EVENT_KOROTH_GO_HOME,
    SAY_KOROTH_1                = 0, // "Who dares to touch Koroth's banner!?"
    SAY_KOROTH_2                = 1  // "You puny thief! Koroth find you! Koroth smash your face in!"
};

G3D::Vector3 const KorothPath[] =
{
    { -2271.431f, 1963.941f, 99.342613f }, { -2284.237f, 1963.801f, 95.656654f }
};

struct npc_koroth_the_hillbreaker : public ScriptedAI
{
    npc_koroth_the_hillbreaker(Creature* creature) : ScriptedAI(creature) { }

    EventMap events;
    bool sceneRunning = false;

    void DoAction(int32 const action) override
    {
        // The banner calls this on open and again on loot release.
        if (action != ACTION_START_KOROTH_EVENT || sceneRunning || me->isInCombat())
            return;

        sceneRunning = true;
        Talk(SAY_KOROTH_1);
        uint32 walk = GilneasMoveSpline(me, KorothPath, true);
        events.ScheduleEvent(EVENT_KOROTH_SAY_2, walk);
        events.ScheduleEvent(EVENT_KOROTH_GO_HOME, walk + 3500);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_KOROTH_SAY_2:
                    Talk(SAY_KOROTH_2);
                    break;
                case EVENT_KOROTH_GO_HOME:
                    if (!me->isInCombat())
                        me->GetMotionMaster()->MoveTargetedHome();
                    sceneRunning = false;
                    break;
            }
        }

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }
};

struct go_koroth_banner : public GameObjectAI
{
    go_koroth_banner(GameObject* go) : GameObjectAI(go) { }

    void OnStateChanged(uint32 state, Unit* /*unit*/) override
    {
        if (state != GO_ACTIVATED && state != GO_JUST_DEACTIVATED)
            return;

        if (Creature* koroth = go->FindNearestCreature(NPC_KOROTH_THE_HILLBREAKER, 80.0f))
            if (koroth->IsAIEnabled)
                koroth->AI()->DoAction(ACTION_START_KOROTH_EVENT);
    }
};

/*######
## Quest 24472 "Introductions Are in Order", once rewarded: Prince Liam Greymane 37065 plants the stolen banner on the road
## before a Forsaken column led by Captain Asther, and Koroth the Hillbreaker 37808, come for his banner, crushes them.
## Players only watch: neither side can be attacked by them.
######*/

enum KorothAgainstForsaken
{
    QUEST_INTRODUCTIONS             = 24472,
    NPC_FORSAKEN_SOLDIER            = 37805,
    NPC_CAPTAIN_ASTHER              = 37806,
    NPC_FORSAKEN_CATAPULT_MARSH     = 37807,
    NPC_KOROTH_CHARGING             = 37808,
    SPELL_PLACE_BANNER              = 70511,
    SPELL_KOROTH_CLUB               = 69851,
    SAY_LIAM_JUST_IN_TIME           = 0,
    YELL_LIAM_NO_FURTHER            = 1,
    YELL_ASTHER_WORTHLESS           = 0,
    YELL_KOROTH_CORPSE_MEN          = 0
};

// the road down to the banner, planted just after its last point
G3D::Vector3 const ForsakenColumnPath[] =
{
    { -2097.21f, 1877.55f, 50.98f }, { -2101.28f, 1871.83f, 47.68f }, { -2104.61f, 1865.64f, 44.66f }, { -2107.32f, 1859.16f, 41.58f },
    { -2109.80f, 1852.58f, 38.73f }, { -2112.48f, 1846.09f, 35.99f }, { -2115.73f, 1839.86f, 33.39f }, { -2119.71f, 1834.08f, 30.68f },
    { -2124.42f, 1828.87f, 28.03f }, { -2129.73f, 1824.27f, 25.56f }, { -2135.51f, 1820.28f, 23.01f }, { -2141.65f, 1816.87f, 20.70f },
    { -2148.08f, 1814.03f, 18.59f }, { -2154.73f, 1811.75f, 16.96f }, { -2161.54f, 1810.02f, 15.36f }, { -2168.46f, 1808.82f, 13.91f },
    { -2175.46f, 1808.13f, 12.93f }, { -2182.48f, 1807.91f, 12.62f }, { -2187.00f, 1808.00f, 12.60f }
};

G3D::Vector3 const KorothChargePath[] =
{
    { -2197.00f, 1845.00f, 15.97f }, { -2193.00f, 1825.00f, 13.21f }, { -2184.00f, 1814.00f, 12.70f }
};

Position const LiamBeforeBannerPos = { -2211.0f, 1809.4f, 12.05f, 0.0f };
Position const KorothChargeSpawnPos = { -2199.40f, 1865.87f, 17.57f, 4.625f };

struct npc_forsaken_column_gilneas : public ScriptedAI
{
    npc_forsaken_column_gilneas(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void MoveInLineOfSight(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }

    // Koroth's club decides, not the damage of either side
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(10000);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

struct npc_koroth_against_forsaken : public ScriptedAI
{
    npc_koroth_against_forsaken(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void MoveInLineOfSight(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        damage = 0;
    }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        Talk(YELL_KOROTH_CORPSE_MEN);
        _scheduler.Schedule(Seconds(2), [this](TaskContext /*context*/)
        {
            uint32 const charge = GilneasMoveSpline(me, KorothChargePath);
            _scheduler.Schedule(Milliseconds(charge), [this](TaskContext /*context*/) { Fight(); });
        });
    }

    std::list<Creature*> GetColumn() const
    {
        std::list<Creature*> column;
        for (uint32 entry : { NPC_FORSAKEN_SOLDIER, NPC_CAPTAIN_ASTHER, NPC_FORSAKEN_CATAPULT_MARSH })
        {
            std::list<Creature*> found;
            me->GetCreatureListWithEntryInGrid(found, entry, 60.0f);
            column.splice(column.end(), found);
        }
        column.remove_if([](Creature* forsaken) { return !forsaken->IsAlive(); });
        return column;
    }

    void Fight()
    {
        me->SetReactState(REACT_DEFENSIVE);
        for (Creature* forsaken : GetColumn())
            if (forsaken->GetEntry() != NPC_FORSAKEN_CATAPULT_MARSH && forsaken->IsAIEnabled)
            {
                forsaken->SetReactState(REACT_DEFENSIVE);
                forsaken->AI()->AttackStart(me);
            }

        _scheduler.Schedule(Seconds(2), [this](TaskContext context)
        {
            std::list<Creature*> column = GetColumn();
            if (column.empty())
            {
                Leave();
                return;
            }

            // the nearest ones fall first, the captain and his catapult last
            column.sort([this](Creature* left, Creature* right)
            {
                bool const leftSoldier = left->GetEntry() == NPC_FORSAKEN_SOLDIER;
                bool const rightSoldier = right->GetEntry() == NPC_FORSAKEN_SOLDIER;
                if (leftSoldier != rightSoldier)
                    return leftSoldier;
                return me->GetExactDist2d(left) < me->GetExactDist2d(right);
            });

            AttackStart(column.front());
            me->CastSpell(column.front(), SPELL_KOROTH_CLUB, true);
            uint32 blows = 3;
            for (Creature* forsaken : column)
            {
                if (!blows--)
                    break;
                me->Kill(forsaken, false);
            }

            context.Repeat(Milliseconds(2500));
        });
    }

    void Leave()
    {
        me->AttackStop();
        me->CombatStop(true);
        me->SetReactState(REACT_PASSIVE);
        me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
        _scheduler.Schedule(Seconds(3), [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(0, KorothChargeSpawnPos);
            me->DespawnOrUnsummon(12000);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
};

struct npc_prince_liam_greymane_marsh : public ScriptedAI
{
    npc_prince_liam_greymane_marsh(Creature* creature) : ScriptedAI(creature) { }

    void sQuestReward(Player* player, Quest const* quest, uint32 /*opt*/) override
    {
        // a second player sees the scene already running
        if (quest->GetQuestId() != QUEST_INTRODUCTIONS || _running)
            return;

        _running = true;
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        Talk(SAY_LIAM_JUST_IN_TIME, player->GetGUID());
        me->GetMotionMaster()->MovePoint(0, LiamBeforeBannerPos);
        SummonColumn();

        _scheduler.Schedule(Milliseconds(4500), [this](TaskContext /*context*/)
        {
            me->SetFacingTo(LiamBeforeBannerPos.GetOrientation());
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
            me->CastSpell(me, SPELL_PLACE_BANNER, true);
        });
        _scheduler.Schedule(Seconds(7), [this](TaskContext /*context*/) { Talk(YELL_LIAM_NO_FURTHER); });
        _scheduler.Schedule(Milliseconds(18500), [this](TaskContext /*context*/)
        {
            if (Creature* asther = me->FindNearestCreature(NPC_CAPTAIN_ASTHER, 100.0f))
                if (asther->IsAIEnabled)
                    asther->AI()->Talk(YELL_ASTHER_WORTHLESS);
        });
        _scheduler.Schedule(Seconds(23), [this](TaskContext /*context*/)
        {
            me->SummonCreature(NPC_KOROTH_CHARGING, KorothChargeSpawnPos, TEMPSUMMON_TIMED_DESPAWN, 90000);
        });
        _scheduler.Schedule(Seconds(65), [this](TaskContext /*context*/)
        {
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
            me->GetMotionMaster()->MoveTargetedHome();
            _running = false;
        });
    }

    // The captain, five ranks of five soldiers and the catapult, each following the road at his own distance behind the captain.
    void SummonColumn()
    {
        static constexpr float CAPTAIN_START = 35.0f; // yards from the first point of the road: the catapult starts behind him
        static constexpr uint8 RANKS = 5;
        static constexpr uint8 SOLDIERS_IN_RANK = 5;

        SummonMarching(NPC_CAPTAIN_ASTHER, CAPTAIN_START, 0.0f, 0.0f);
        for (uint8 rank = 0; rank < RANKS; ++rank)
            for (uint8 file = 0; file < SOLDIERS_IN_RANK; ++file)
                SummonMarching(NPC_FORSAKEN_SOLDIER, CAPTAIN_START, 4.0f + rank * 2.4f, (file - SOLDIERS_IN_RANK / 2) * 1.8f);
        SummonMarching(NPC_FORSAKEN_CATAPULT_MARSH, CAPTAIN_START, 21.0f, 0.0f);
    }

    // a point of the road, `along` yards from its start and `aside` yards to its left
    static G3D::Vector3 GetRoadPoint(float along, float aside)
    {
        size_t const last = std::extent<decltype(ForsakenColumnPath)>::value - 1;
        for (size_t i = 0; i < last; ++i)
        {
            G3D::Vector3 const step = ForsakenColumnPath[i + 1] - ForsakenColumnPath[i];
            float const length = step.length();
            if (along <= length || i + 1 == last)
            {
                float const flat = std::sqrt(step.x * step.x + step.y * step.y);
                G3D::Vector3 const point = ForsakenColumnPath[i] + step * (along / length);
                return G3D::Vector3(point.x - step.y / flat * aside, point.y + step.x / flat * aside, point.z);
            }
            along -= length;
        }
        return ForsakenColumnPath[last];
    }

    void SummonMarching(uint32 entry, float start, float behind, float aside)
    {
        static constexpr float MARCH_SPEED = 5.0f;
        static constexpr float STEP = 5.0f;

        float roadLength = 0.0f;
        for (size_t i = 1; i < std::extent<decltype(ForsakenColumnPath)>::value; ++i)
            roadLength += (ForsakenColumnPath[i] - ForsakenColumnPath[i - 1]).length();

        G3D::Vector3 const from = GetRoadPoint(start - behind, aside);
        G3D::Vector3 const next = GetRoadPoint(start - behind + STEP, aside);
        TempSummon* forsaken = me->SummonCreature(entry, from.x, from.y, from.z + 0.3f, std::atan2(next.y - from.y, next.x - from.x), TEMPSUMMON_TIMED_DESPAWN, 90000);
        if (!forsaken)
            return;

        Movement::PointsArray path;
        path.push_back(from);
        float const march = roadLength - start;
        uint32 const steps = std::max<uint32>(uint32(march / STEP), 1);
        for (uint32 i = 1; i <= steps; ++i)
        {
            G3D::Vector3 point = GetRoadPoint(start - behind + march * i / steps, aside);
            point.z += 1.0f;
            forsaken->UpdateGroundPositionZ(point.x, point.y, point.z);
            path.push_back(point);
        }

        Movement::MoveSplineInit init(*forsaken);
        init.MovebyPath(path);
        init.SetSmooth();
        init.SetUncompressed();
        init.SetWalk(false);
        init.SetVelocity(MARCH_SPEED);
        init.Launch();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        ScriptedAI::UpdateAI(diff);
    }

private:
    TaskScheduler _scheduler;
    bool _running = false;
};

/*######
## Quest 24646 "Take Back What's Ours": the Horn of Tal'doren (71061) calls Tobias Mistmantle 38029 and his trackers 38027.
## They keep the Veteran Dark Rangers 38022 of the Woods' End Cabin busy while the player takes the scythe, then retreat.
######*/

enum WoodsEndCabin
{
    NPC_TOBIAS_AT_THE_CABIN     = 38029,
    NPC_TALDOREN_TRACKER        = 38027,
    NPC_VETERAN_DARK_RANGER     = 38022,
    YELL_TOBIAS_KEEP_OCCUPIED   = 0,
    YELL_TOBIAS_FALL_BACK       = 1
};

struct npc_taldoren_tracker : public ScriptedAI
{
    npc_taldoren_tracker(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }

    // a diversion: nobody falls on either side
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        damage = 0;
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
    {
        if (damage >= victim->GetHealth())
            damage = victim->GetHealth() - 1;
    }
};

struct npc_tobias_mistmantle_cabin : public ScriptedAI
{
    npc_tobias_mistmantle_cabin(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    // the horn has been blown by this player
    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (_running)
            return;

        _running = true;
        Talk(YELL_TOBIAS_KEEP_OCCUPIED, guid);

        std::list<Creature*> rangers;
        me->GetCreatureListWithEntryInGrid(rangers, NPC_VETERAN_DARK_RANGER, 90.0f);
        for (Creature* ranger : rangers)
        {
            if (!ranger->IsAlive())
                continue;

            Position const pos = me->GetNearPosition(frand(3.0f, 9.0f), frand(-1.2f, 1.2f));
            Creature* tracker = me->SummonCreature(NPC_TALDOREN_TRACKER, pos, TEMPSUMMON_TIMED_DESPAWN, 40000);
            if (!tracker)
                continue;

            _trackers.insert(tracker->GetGUID());
            _rangers.insert(ranger->GetGUID());

            // the way to the cabin is free for the players
            ranger->CombatStop(true);
            ranger->DeleteThreatList();
            ranger->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            ranger->AI()->AttackStart(tracker);
            tracker->AI()->AttackStart(ranger);
        }

        _scheduler.Schedule(Seconds(25), [this](TaskContext /*context*/) { Retreat(); });
    }

    void Retreat()
    {
        Talk(YELL_TOBIAS_FALL_BACK);

        for (ObjectGuid const& guid : _trackers)
            if (Creature* tracker = ObjectAccessor::GetCreature(*me, guid))
            {
                tracker->CombatStop(true);
                tracker->DeleteThreatList();
                tracker->SetReactState(REACT_PASSIVE);
                tracker->GetMotionMaster()->MovePoint(0, me->GetPosition());
                tracker->DespawnOrUnsummon(6000);
            }

        for (ObjectGuid const& guid : _rangers)
            if (Creature* ranger = ObjectAccessor::GetCreature(*me, guid))
            {
                ranger->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                if (ranger->IsAlive())
                    ranger->AI()->EnterEvadeMode();
            }

        _trackers.clear();
        _rangers.clear();
        _running = false;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    GuidSet _trackers;
    GuidSet _rangers;
    bool _running = false;
};

// Horn of Tal'doren - 71061
class spell_gilneas_horn_of_taldoren : public SpellScript
{
    PrepareSpellScript(spell_gilneas_horn_of_taldoren);

    void HandleAfterCast()
    {
        if (Creature* tobias = GetCaster()->FindNearestCreature(NPC_TOBIAS_AT_THE_CABIN, 120.0f))
            if (tobias->IsAIEnabled)
                tobias->AI()->SetGUID(GetCaster()->GetGUID(), 0);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_gilneas_horn_of_taldoren::HandleAfterCast);
    }
};

/*######
## Quest 24592 "Betrayal at Tempest's Reach", once rewarded: Lord Godfrey 37875, alone against King Genn Greymane 37876, runs to
## the cliff and jumps rather than have a worgen for a king.
######*/

enum BetrayalAtTempestsReach
{
    QUEST_BETRAYAL              = 24592,
    NPC_LORD_GODFREY_REACH      = 37875,
    SAY_GENN_IT_IS_OVER         = 0,
    SAY_GODFREY_SOONER_DIE      = 0,
    ACTION_GODFREY_FLEES        = 1,
    POINT_GODFREY_CLIFF         = 1,
    POINT_GODFREY_SEA           = 2
};

Position const GodfreyCliffPos = { -2072.5f, 947.9f, 68.5f, 0.0f };
Position const GodfreySeaPos = { -2091.5f, 928.8f, -2.0f, 0.0f };

struct npc_lord_godfrey_tempests_reach : public ScriptedAI
{
    npc_lord_godfrey_tempests_reach(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _fleeing = false;
    }

    void DoAction(int32 const action) override
    {
        if (action != ACTION_GODFREY_FLEES || _fleeing)
            return;

        _fleeing = true;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        Talk(SAY_GODFREY_SOONER_DIE);
        _scheduler.Schedule(Milliseconds(5500), [this](TaskContext /*context*/)
        {
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(POINT_GODFREY_CLIFF, GodfreyCliffPos);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!_fleeing)
            return;

        if (type == POINT_MOTION_TYPE && id == POINT_GODFREY_CLIFF)
            me->GetMotionMaster()->MoveJump(GodfreySeaPos.GetPositionX(), GodfreySeaPos.GetPositionY(), GodfreySeaPos.GetPositionZ(), 0.0f, 9.0f, 7.0f, POINT_GODFREY_SEA);
        else if (type == EFFECT_MOTION_TYPE && id == POINT_GODFREY_SEA)
        {
            // back on the hill for the next player
            me->SetRespawnDelay(45);
            me->DespawnOrUnsummon(500);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!_fleeing)
            ScriptedAI::UpdateAI(diff);
    }

private:
    TaskScheduler _scheduler;
    bool _fleeing = false;
};

struct npc_king_genn_tempests_reach : public ScriptedAI
{
    npc_king_genn_tempests_reach(Creature* creature) : ScriptedAI(creature) { }

    void sQuestReward(Player* /*player*/, Quest const* quest, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_BETRAYAL || _running)
            return;

        Creature* godfrey = me->FindNearestCreature(NPC_LORD_GODFREY_REACH, 20.0f, true);
        if (!godfrey)
            return;

        _running = true;
        me->SetFacingToObject(godfrey);
        Talk(SAY_GENN_IT_IS_OVER);
        _scheduler.Schedule(Seconds(5), [this](TaskContext /*context*/)
        {
            if (Creature* godfrey = me->FindNearestCreature(NPC_LORD_GODFREY_REACH, 20.0f, true))
                if (godfrey->IsAIEnabled)
                    godfrey->AI()->DoAction(ACTION_GODFREY_FLEES);
        });
        _scheduler.Schedule(Seconds(20), [this](TaskContext /*context*/)
        {
            me->SetFacingTo(me->GetHomePosition().GetOrientation());
            _running = false;
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        ScriptedAI::UpdateAI(diff);
    }

private:
    TaskScheduler _scheduler;
    bool _running = false;
};

/*######
## npc_stout_mountain_horse 38765: the rides of 14465 "To Greymane Manor" (Gwen Armstead, Duskhaven, path 38765)
## and 24677 "Flank the Forsaken" (Lord Hewell -> Livery Outpost, path 387650). Both are summoned by 72772 with the
## summoner seated. The seat can control the horse, so the AI drives the ride itself, point by point, reading the
## paths from `waypoints`.
######*/

enum StoutMountainHorse
{
    PATH_DUSKHAVEN_TO_MANOR     = 38765,    // 14465, gates at points 3 and 13
    PATH_HEWELL_TO_LIVERY       = 387650,   // 24677
    GO_DUSKHAVEN_GATE_1         = 196863,
    GO_DUSKHAVEN_GATE_2         = 196864,
    POINT_RIDE_BASE             = 1000
};

Position const LordHewellPos = { -2041.39f, 975.445f, 70.1487f, 0.0f };

struct npc_stout_mountain_horse : public ScriptedAI
{
    npc_stout_mountain_horse(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }
    void OnCharmed(bool /*apply*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (!who || !who->IsPlayer())
            return;

        if (!apply)
        {
            // off the horse, at the end or halfway: the player moves on his own again
            who->ToPlayer()->SetClientControl(who, true);
            if (!_arrived)
                me->DespawnOrUnsummon(1000);
            return;
        }

        if (_started)
            return;

        _started = true;
        // nobody rides as a cat or a bear
        who->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        who->ToPlayer()->SetClientControl(me, false);
        _pathId = me->GetDistance2d(LordHewellPos.GetPositionX(), LordHewellPos.GetPositionY()) < 60.0f ? PATH_HEWELL_TO_LIVERY : PATH_DUSKHAVEN_TO_MANOR;
        // a copy: reloading the waypoints frees the path while the ride goes on
        _points.clear();
        if (WPPath* path = sSmartWaypointMgr->GetPath(_pathId))
            for (auto const& node : *path)
                if (node.second)
                    _points[node.first] = Position(node.second->x, node.second->y, node.second->z);

        if (_points.empty())
        {
            Finish();
            return;
        }

        _lastPoint = _points.rbegin()->first;

        _point = 1;
        me->SetWalk(false);
        _scheduler.Schedule(Seconds(1), [this](TaskContext /*context*/) { MoveNext(); });
    }

    void MoveNext()
    {
        _legMs = 0;
        auto itr = _points.find(_point);
        if (itr == _points.end())
        {
            if (++_point > _lastPoint)
                Finish();
            else
                MoveNext();
            return;
        }

        Position const& wp = itr->second;
        me->GetMotionMaster()->MovePoint(POINT_RIDE_BASE + _point, wp.GetPositionX(), wp.GetPositionY(), wp.GetPositionZ(), false);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || !_started || _arrived || pointId != POINT_RIDE_BASE + _point)
            return;

        uint32 delayMs = 1;
        if (_pathId == PATH_DUSKHAVEN_TO_MANOR && (_point == 3 || _point == 13))
        {
            if (GameObject* gate = me->FindNearestGameObject(_point == 3 ? GO_DUSKHAVEN_GATE_1 : GO_DUSKHAVEN_GATE_2, 30.0f))
            {
                gate->SetLootState(GO_READY);
                gate->UseDoorOrButton();
            }
            delayMs = 1000;
        }

        if (++_point > _lastPoint)
        {
            _scheduler.Schedule(Milliseconds(delayMs), [this](TaskContext /*context*/) { Finish(); });
            return;
        }

        _scheduler.Schedule(Milliseconds(delayMs), [this](TaskContext /*context*/) { MoveNext(); });
    }

    void Finish()
    {
        _arrived = true;
        if (Vehicle* kit = me->GetVehicleKit())
            kit->RemoveAllPassengers();
        me->DespawnOrUnsummon(1500);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        // Stall guard: a leg that does not finish in 20 s is re-issued (blocked spline or lost inform).
        if (_started && !_arrived && !_points.empty())
        {
            _legMs += diff;
            if (_legMs >= 20000)
                MoveNext();
        }
    }

private:
    TaskScheduler _scheduler;
    std::map<uint32, Position> _points;
    uint32 _pathId = 0;
    uint32 _point = 0;
    uint32 _lastPoint = 0;
    uint32 _legMs = 0;
    bool _started = false;
    bool _arrived = false;
};

/*######
## Quest 24904 "The Battle for Gilneas City" (ported from LoA-Pandaria-Playerbots, after mopcore gilneas.cpp).
## Krennan Aranas 38553 ("Let us take back our city!") summons Prince Liam 38218, who gives his speech and leads
## 30 militia through checkpoints (merchant district, military district, the jail, Greymane Court); each district
## is held until its Forsaken are cleared or a time cap runs out. At Greymane Court Sylvanas 38469 (25% or time
## cap) wails, shoots Genn and Liam takes the arrow; every player on the quest within 150 yd of Liam gets credit
## 38854. Late players can ask Krennan for a teleport to the army.
######*/
namespace GilneasBattle
{
    enum
    {
        QUEST_THE_BATTLE_FOR_GILNEAS_CITY   = 24904,

        NPC_PRINCE_LIAM_BATTLE              = 38218,
        NPC_GILNEAN_MILITIA_BATTLE          = 38221,
        NPC_LORNA_CROWLEY_BATTLE            = 38426,
        NPC_GOREROT                         = 38331,
        NPC_DARIUS_CROWLEY_BATTLE           = 38415,
        NPC_SYLVANAS_BATTLE                 = 38469,
        NPC_GENN_BATTLE                     = 38470,
        NPC_BATTLE_CREDIT                   = 38854,
        NPC_FORSAKEN_CROSSBOWMAN            = 38210,
        NPC_VILE_ABOMINATION                = 38420,
        NPC_FORSAKEN_INFANTRY               = 38192,
        NPC_EMBERSTONE_CANNON               = 38424,
        NPC_FREED_EMBERSTONE_VILLAGER       = 38425,
        SPELL_EMBERSTONE_CANNON             = 72013,    // vehicle bar spell, missile 72009 at a dest

        GOSSIP_MENU_KRENNAN_BATTLE          = 11061,    // option 0 "Let us take back our city!" (BT 38484)
        GOSSIP_ACTION_START_BATTLE          = 1001,
        GOSSIP_ACTION_GM_RESET              = 1002,
        GOSSIP_ACTION_JOIN_BATTLE           = 1003,

        SPELL_SOLDIER_OF_GILNEAS            = 72069,
        SPELL_BANSHEE_QUEENS_WAIL           = 72113,
        // 72116 "Shoot Liam" (cata) showed a grey square instead of the arrow in the 7.3.5 client; Liam's death is
        // scripted anyway (damage is capped, Kill(me) later), so the shot is only a visual: the plain NPC
        // "Shoot" 6660 (SpellVisual 10208, an arrow every archer uses).
        SPELL_SHOOT_LIAM                    = 6660,
        SPELL_GREYMANE_TRANSFORM_FX         = 86141,
        SPELL_KNEEL                         = 68442,
        SPELL_GOREROT_SMASH                 = 71774,
        SPELL_GOREROT_THUNDERCLAP           = 8078,

        PHASEMASK_BATTLE                    = 262144,
        MILITIA_COUNT                       = 30,

        // creature_text (Liam: groups 20+, his groups 1/3/4 hold old sniffed rows)
        SAY_LIAM_SPEECH_FIRST               = 20,       // 20..26 speech, 26 = "FOR GILNEAS!!!"
        SAY_LIAM_SPEECH_LAST                = 26,
        SAY_LIAM_ATTACK                     = 27,
        SAY_LIAM_PUSH_BACK                  = 28,
        SAY_LIAM_ABOMINATIONS               = 29,
        SAY_LIAM_LORNA                      = 30,
        SAY_LIAM_CROWLEY_AHEAD              = 31,
        SAY_LIAM_FATHER                     = 32,       // added by SQL 2026_10_04_38 (BT 38369)
        SAY_LIAM_WE_DID_IT                  = 33,       // BT 38371
        SAY_LIAM_TOOK_BACK                  = 34,       // BT 38372
        SAY_LIAM_COMBAT                     = 35,       // "Your time is up, Forsaken scum!" / "Gilneas will prevail!"
        SAY_LORNA_CANNONS                   = 0,
        SAY_GOREROT_CRUSH                   = 1,        // group 0 holds EN+DE sniffed rows
        SAY_CROWLEY_CATAPULTS               = 0,
        SAY_CROWLEY_JOIN_FATHER             = 1,
        SAY_GENN_BLOCK_RETREAT              = 0,
        SAY_GENN_SYLVANAS                   = 1,
        SAY_GENN_LIAM_NO                    = 2,
        SAY_SYLVANAS_ENOUGH                 = 0,
        SAY_SYLVANAS_STUBBORN               = 1,
        SAY_SYLVANAS_WASTE                  = 2,        // added by SQL 2026_10_04_38 (BT 38370)

        ACTION_START_BATTLE                 = 1,
        ACTION_RESET_BATTLE                 = 2,
        ACTION_START_FINALE                 = 3,

        DATA_BATTLE_RUNNING                 = 1,
        GUID_BATTLE_LIAM                    = 1,

        POINT_CHECKPOINT_BASE               = 100,
        POINT_FINALE_SHIELD                 = 200,
    };

    Position const LiamStartPos = { -1408.661f, 1260.017f, 36.51123f, 1.79f };   // mopcore gilneas.cpp:5126
    Position const LornaCannonPos = { -1549.20f, 1285.96f, 10.48f, 3.47f };      // mopcore gilneas.cpp:5236
    // Retail run (map 70.09,51.77): the player mans a cannon at the head of the bridge to the military district and
    // fires along it at the Vile Abominations standing on it (x -1628..-1667, y ~1305). Facing west.
    Position const BridgeCannonPos[] =
    {
        { -1611.0f, 1305.5f, 18.6f, 3.14f },
        { -1611.0f, 1310.0f, 18.6f, 3.14f },
        { -1611.0f, 1314.5f, 18.6f, 3.14f },
    };
    Position const SylvanasFleePos = { -1634.634f, 1631.859f, 21.21159f, 0.0f }; // mopcore gilneas.cpp:5838

    struct BattleCheckpoint
    {
        Position Pos;
        int8 LiamSay;            // on arrival, -1 none
        uint32 HoldEntry;        // stay until no living creature of this entry is within HoldRadius
        float HoldRadius;
        uint32 MaxHoldMs;
    };

    BattleCheckpoint const Checkpoints[] =
    {
        // Merchant Square route from the retail run (map coords 65.5,21.8 -> 59.9,23.8 -> 58.9,31.4 -> 67.1,43.8):
        // through the gate the army goes north into the square, then west and south-west, not straight left.
        // Forsaken respawn in 60 s and wander: a 45 yd "cleared" check never passed and Liam always waited the full cap.
        // Clear radius is 25 yd now and the caps shorter (merchant square ~2.2 min in total, retail ~3 min).
        { { -1447.40f, 1400.30f, 35.64f, 0.0f }, SAY_LIAM_ATTACK,        NPC_FORSAKEN_INFANTRY,    25.0f,  45000 }, // into the square
        { { -1492.60f, 1409.30f, 35.64f, 0.0f }, -1,                     NPC_FORSAKEN_INFANTRY,    25.0f,  30000 },
        { { -1556.00f, 1327.00f, 35.64f, 0.0f }, SAY_LIAM_PUSH_BACK,     NPC_FORSAKEN_INFANTRY,    25.0f,  60000 }, // merchant district
        { { -1606.50f, 1309.89f, 18.15f, 0.0f }, SAY_LIAM_ABOMINATIONS,  NPC_VILE_ABOMINATION,     40.0f,  60000 }, // military district: abominations on the bridge, 30-60 yd; cannons fire
        // Straight over the bridge (retail map 70.65,65.11), not off to the side at (-1664, 1344).
        { { -1690.00f, 1306.00f, 19.90f, 0.0f }, SAY_LIAM_CROWLEY_AHEAD, NPC_VILE_ABOMINATION,     25.0f,  30000 },
        { { -1710.65f, 1409.97f, 21.75f, 0.0f }, -1,                     NPC_GOREROT,              80.0f, 180000 }, // the jail
        { { -1763.86f, 1510.76f, 26.31f, 0.0f }, -1,                     0,                         0.0f,   5000 },
        { { -1732.65f, 1596.46f, 20.57f, 0.0f }, -1,                     0,                         0.0f,   6000 }, // Greymane Court
        { { -1690.00f, 1615.00f, 20.50f, 0.0f }, -1,                     NPC_SYLVANAS_BATTLE,     100.0f, 120000 }, // Sylvanas
    };

    uint8 const CheckpointCount = uint8(sizeof(Checkpoints) / sizeof(Checkpoints[0]));
    uint8 const CheckpointMilitary = 3;
    uint8 const CheckpointJail = 5;
    uint8 const CheckpointCourt = 7;
    uint8 const CheckpointSylvanas = 8;
    // t439 build 6: the march stalled in combat between checkpoints (the leg timer only ran out of combat) and the
    // 25-min cap fired right after the 4th checkpoint. Liam now marches passive, legs are capped in or out of combat,
    // and the cap runs from the march start: worst case 9 legs x 120 s + holds 611 s = ~28 min < 40 min.
    uint32 const LegTimeoutMs = 120000;     // a leg that takes longer is finished by a short teleport (stall guard)
    uint32 const BattleTimeoutMs = 2400000; // 40 min after the march starts: the battle is abandoned without credit
}

// Gilnean Militia 38221 summoned by Liam for 24904. With the default AI a militiaman evaded home after each kill
// (Unit::Attack refuses while evading), so he strolled back while Liam fought, and stood idle with a victim out of
// reach. In the battle he skips evade, picks the next Forsaken himself and builds threat so the Forsaken fight the
// army, not only Liam and the players. Static spawns keep plain ScriptedAI behaviour.
struct npc_gilnean_militia_battle : public ScriptedAI
{
    npc_gilnean_militia_battle(Creature* creature) : ScriptedAI(creature) { }

    Creature* GetLiam() const
    {
        if (!me->isSummon())
            return nullptr;
        Unit* summoner = me->ToTempSummon()->GetSummoner();
        return summoner && summoner->GetEntry() == GilneasBattle::NPC_PRINCE_LIAM_BATTLE ? summoner->ToCreature() : nullptr;
    }

    void EnterEvadeMode() override
    {
        if (!GetLiam())
        {
            ScriptedAI::EnterEvadeMode();
            return;
        }

        // No walk home: drop combat and let the next scan (or Liam's regroup) take over.
        me->CombatStop(true);
        me->DeleteThreatList();
        _scanMs = 0;
    }

    void AttackStart(Unit* who) override
    {
        if (!GetLiam())
        {
            ScriptedAI::AttackStart(who);
            return;
        }

        // Surround the target, each from his own side: plain chase stacked the whole army on one spot.
        // The chase generator ignores the angle when the offset is 0 (contact point), so keep a small offset,
        // still inside melee range.
        if (who && me->Attack(who, true))
            me->GetMotionMaster()->MoveChase(who, 0.5f, frand(0.0f, 2.0f * float(M_PI)));
    }

    void UpdateAI(uint32 diff) override
    {
        Creature* liam = GetLiam();
        if (liam && liam->IsAlive())
        {
            if (_scanMs <= diff)
            {
                _scanMs = 1000;
                Unit* victim = me->getVictim();
                // Left behind (Liam marched on while we fought): drop the fight and catch up, Liam's regroup
                // tick sets the follow.
                if (!me->IsWithinDistInMap(liam, 35.0f))
                {
                    if (me->isInCombat() || victim)
                    {
                        me->CombatStop(true);
                        me->DeleteThreatList();
                        me->GetMotionMaster()->MoveFollow(liam, 3.0f, frand(0.0f, 2.0f * float(M_PI)));
                    }
                }
                else if (!victim || !victim->IsAlive() || !liam->IsWithinDistInMap(victim, 35.0f))
                {
                    // Only fight around Liam, or the army scatters over the district.
                    Unit* enemy = me->SelectNearestTarget(liam->isInCombat() ? 30.0f : 12.0f);
                    if (enemy && !liam->IsWithinDistInMap(enemy, 30.0f))
                        enemy = nullptr;
                    if (!enemy && liam->isInCombat())
                        enemy = liam->getVictim();
                    if (enemy && enemy->IsAlive())
                        AttackStart(enemy);
                }
                else if (victim->GetTypeId() == TYPEID_UNIT)
                    victim->AddThreat(me, 25.0f); // hold aggro: ~25 threat/s each militiaman
            }
            else
                _scanMs -= diff;
        }

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _scanMs = 0;
};

// Prince Liam Greymane 38218: the battle leader when summoned by Krennan; a plain fighter as the static spawn.
struct npc_prince_liam_greymane_gilneas : public ScriptedAI
{
    npc_prince_liam_greymane_gilneas(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    void Reset() override
    {
        if (_started)
            return;
        _leader = me->isSummon();
    }

    void DoAction(int32 action) override
    {
        using namespace GilneasBattle;

        if (action == ACTION_START_BATTLE && _leader && !_started)
            StartBattle();
        else if (action == ACTION_START_FINALE && _started && !_finale)
            StartFinale();
        else if (action == ACTION_RESET_BATTLE)
            EndBattle(false);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == GilneasBattle::DATA_BATTLE_RUNNING ? uint32(_started && !_ended) : 0;
    }

    void StartBattle()
    {
        using namespace GilneasBattle;

        _started = true;
        _battleMs = 0;
        // Players on foot outran by Liam (template run speed ~1.5x a player): lead at player pace.
        me->SetSpeed(MOVE_RUN, 1.0f, true);
        me->SetReactState(REACT_AGGRESSIVE);
        DoCast(me, SPELL_SOLDIER_OF_GILNEAS, true);

        // The army gathers around Liam during the speech.
        for (uint8 i = 0; i < MILITIA_COUNT; ++i)
        {
            float x, y, z;
            me->GetNearPoint(me, x, y, z, 0.0f, frand(3.0f, 12.0f), me->GetOrientation() + float(M_PI) + frand(-1.5f, 1.5f));
            if (TempSummon* militia = me->SummonCreature(NPC_GILNEAN_MILITIA_BATTLE, x, y, z, me->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                militia->SetHomePosition(militia->GetPosition());
        }

        // Speech (mopcore timings), then the march. Players have about a minute to join.
        uint32 delayMs = 5000;
        uint32 const gaps[] = { 10000, 10000, 12000, 10000, 12000, 5500, 1500 };
        for (uint8 line = SAY_LIAM_SPEECH_FIRST; line <= SAY_LIAM_SPEECH_LAST; ++line)
        {
            _scheduler.Schedule(std::chrono::milliseconds(delayMs), [this, line](TaskContext /*context*/) { Talk(line); });
            delayMs += gaps[line - SAY_LIAM_SPEECH_FIRST];
        }

        _scheduler.Schedule(std::chrono::milliseconds(delayMs), [this](TaskContext /*context*/)
        {
            for (ObjectGuid guid : _summons)
                if (Creature* militia = ObjectAccessor::GetCreature(*me, guid))
                    militia->HandleEmoteCommand(EMOTE_ONESHOT_BATTLE_ROAR);
            _marching = true;
            _checkpoint = 0;
            MoveToCheckpoint();
        });

        // Keep the army together and the morale aura up.
        _scheduler.Schedule(3s, [this](TaskContext context)
        {
            KeepArmyTogether();
            if (!me->HasAura(SPELL_SOLDIER_OF_GILNEAS))
                DoCast(me, SPELL_SOLDIER_OF_GILNEAS, true);
            if (!_ended)
                context.Repeat(1500ms);
        });
    }

    void KeepArmyTogether()
    {
        uint8 index = 0;
        for (ObjectGuid guid : _summons)
        {
            Creature* militia = ObjectAccessor::GetCreature(*me, guid);
            ++index;
            // _summons also holds Lorna and the Emberstone Cannons: those must not be dragged along with the army.
            if (!militia || !militia->IsAlive() || militia->GetEntry() != GilneasBattle::NPC_GILNEAN_MILITIA_BATTLE)
                continue;

            // Target picking lives in npc_gilnean_militia_battle; here only regroup the idle ones.
            militia->SetHomePosition(me->GetPosition());
            if (militia->isInCombat() || militia->getVictim())
                continue;

            if (militia->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE || !militia->IsWithinDistInMap(me, 30.0f))
                militia->GetMotionMaster()->MoveFollow(me, 2.0f + float(index % 6) * 1.5f, float(M_PI) / 2.0f + float(index) * float(M_PI) / float(GilneasBattle::MILITIA_COUNT));
        }
    }

    void MoveToCheckpoint(bool newLeg = true)
    {
        using namespace GilneasBattle;

        if (_checkpoint >= CheckpointCount)
            return;

        if (newLeg)
            _legMs = 0;
        _holding = false;
        // Lead the march: do not stop to duel every Forsaken on the way (the militia fight); fight at the checkpoints.
        me->SetReactState(REACT_PASSIVE);
        if (me->isInCombat())
            me->CombatStop(true);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(POINT_CHECKPOINT_BASE + _checkpoint, Checkpoints[_checkpoint].Pos);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        using namespace GilneasBattle;

        if (type != POINT_MOTION_TYPE || !_marching || _holding)
            return;

        if (pointId == POINT_CHECKPOINT_BASE + _checkpoint)
            _scheduler.Schedule(1ms, [this](TaskContext /*context*/) { ReachedCheckpoint(); });
    }

    void ReachedCheckpoint()
    {
        using namespace GilneasBattle;

        if (_holding || _checkpoint >= CheckpointCount)
            return;

        _holding = true;
        _holdMs = 0;
        _finishing = false;
        BattleCheckpoint const& cp = Checkpoints[_checkpoint];
        me->SetHomePosition(me->GetPosition());
        me->SetReactState(REACT_AGGRESSIVE);

        if (cp.LiamSay >= 0)
            Talk(uint8(cp.LiamSay));

        switch (_checkpoint)
        {
            case CheckpointMilitary:
                // Lorna and the Emberstone villagers roll in the cannons.
                if (TempSummon* lorna = me->SummonCreature(NPC_LORNA_CROWLEY_BATTLE, LornaCannonPos, TEMPSUMMON_TIMED_DESPAWN, 120000))
                {
                    lorna->SetWalk(false);
                    lorna->GetMotionMaster()->MoveFollow(me, 3.0f, float(M_PI) / 2.0f);
                    ObjectGuid lornaGuid = lorna->GetGUID();
                    _scheduler.Schedule(8s, [this, lornaGuid](TaskContext /*context*/)
                    {
                        if (Creature* lorna = ObjectAccessor::GetCreature(*me, lornaGuid))
                            lorna->AI()->Talk(SAY_LORNA_CANNONS);
                    });
                    _scheduler.Schedule(14s, [this](TaskContext /*context*/) { Talk(SAY_LIAM_LORNA); });
                }
                // The static Emberstone Cannons down the stairs (148893-148895, phase 16384) belong to Lorna's earlier
                // quest. The battle ones stand at the head of the bridge, manned by Emberstone villagers who fire
                // at the abominations while no player sits in them.
                _cannonGuids.clear();
                for (Position const& pos : BridgeCannonPos)
                    if (TempSummon* cannon = me->SummonCreature(NPC_EMBERSTONE_CANNON, pos, TEMPSUMMON_TIMED_DESPAWN, 150000))
                    {
                        _cannonGuids.push_back(cannon->GetGUID());
                        // Template faction 35 is friendly to all, so its own shots (no player inside) hit no one.
                        cannon->setFaction(me->getFaction());
                        float x, y, z;
                        cannon->GetNearPoint(cannon, x, y, z, 0.0f, 2.0f, float(M_PI) / 2.0f);
                        me->SummonCreature(NPC_FREED_EMBERSTONE_VILLAGER, x, y, z, pos.GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 150000);
                    }
                _scheduler.Schedule(4s, [this](TaskContext context)
                {
                    bool any = false;
                    for (ObjectGuid guid : _cannonGuids)
                        if (Creature* cannon = ObjectAccessor::GetCreature(*me, guid))
                        {
                            any = true;
                            if (cannon->GetVehicleKit() && !cannon->GetVehicleKit()->HasEmptySeat(0))
                                continue;   // a player fires this one
                            if (Creature* abom = cannon->FindNearestCreature(NPC_VILE_ABOMINATION, 70.0f))
                                cannon->CastSpell(abom->GetPositionX(), abom->GetPositionY(), abom->GetPositionZ(), SPELL_EMBERSTONE_CANNON, true);
                        }
                    if (any)
                        context.Repeat(4s, 6s);
                });
                break;
            case CheckpointJail:
                if (Creature* gorerot = me->FindNearestCreature(NPC_GOREROT, 80.0f))
                    gorerot->AI()->Talk(SAY_GOREROT_CRUSH);
                // The static Darius stands at Greymane Court; his worgen fight Gorerot at the jail.
                if (Creature* crowley = me->FindNearestCreature(NPC_DARIUS_CROWLEY_BATTLE, 80.0f))
                    _crowleyGuid = crowley->GetGUID();
                else
                {
                    float x, y, z;
                    me->GetNearPoint(me, x, y, z, 0.0f, 6.0f, me->GetOrientation() - float(M_PI) / 2.0f);
                    if (TempSummon* crowley = me->SummonCreature(NPC_DARIUS_CROWLEY_BATTLE, x, y, z, me->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                    {
                        _crowleyGuid = crowley->GetGUID();
                        if (Creature* gorerot = me->FindNearestCreature(NPC_GOREROT, 80.0f))
                            crowley->AI()->AttackStart(gorerot);
                    }
                }
                _scheduler.Schedule(4s, [this](TaskContext /*context*/)
                {
                    if (Creature* crowley = ObjectAccessor::GetCreature(*me, _crowleyGuid))
                        crowley->AI()->Talk(SAY_CROWLEY_CATAPULTS);
                });
                break;
            case CheckpointCourt:
                if (Creature* genn = me->FindNearestCreature(NPC_GENN_BATTLE, 100.0f))
                {
                    genn->AI()->Talk(SAY_GENN_BLOCK_RETREAT);
                    ObjectGuid gennGuid = genn->GetGUID();
                    _scheduler.Schedule(4s, [this, gennGuid](TaskContext /*context*/)
                    {
                        Creature* genn = ObjectAccessor::GetCreature(*me, gennGuid);
                        if (!genn)
                            return;
                        genn->AI()->Talk(SAY_GENN_SYLVANAS);
                        genn->CastSpell(genn, SPELL_GREYMANE_TRANSFORM_FX, true);
                        if (Creature* sylvanas = me->FindNearestCreature(NPC_SYLVANAS_BATTLE, 120.0f))
                            genn->AI()->AttackStart(sylvanas);
                    });
                }
                break;
            case CheckpointSylvanas:
                if (Creature* sylvanas = me->FindNearestCreature(NPC_SYLVANAS_BATTLE, 120.0f))
                {
                    sylvanas->AI()->SetGUID(me->GetGUID(), GUID_BATTLE_LIAM);
                    AttackStart(sylvanas);
                    for (ObjectGuid guid : _summons)
                        if (Creature* militia = ObjectAccessor::GetCreature(*me, guid))
                            if (militia->IsAlive() && militia->GetEntry() == NPC_GILNEAN_MILITIA_BATTLE)
                                militia->AI()->AttackStart(sylvanas);
                }
                break;
            default:
                break;
        }
    }

    bool HoldOver() const
    {
        using namespace GilneasBattle;

        BattleCheckpoint const& cp = Checkpoints[_checkpoint];
        if (_holdMs >= cp.MaxHoldMs)
            return true;
        if (_holdMs < 5000)
            return false;
        if (!cp.HoldEntry)
            return true;
        return me->FindNearestCreature(cp.HoldEntry, cp.HoldRadius, true) == nullptr;
    }

    void AdvanceCheckpoint()
    {
        using namespace GilneasBattle;

        if (_checkpoint == CheckpointJail)
            if (Creature* crowley = ObjectAccessor::GetCreature(*me, _crowleyGuid))
            {
                crowley->AI()->Talk(SAY_CROWLEY_JOIN_FATHER);
                if (crowley->isSummon())
                    crowley->DespawnOrUnsummon(15000);
            }

        if (_checkpoint == CheckpointSylvanas)
        {
            // Time cap at Sylvanas: she breaks off the fight herself.
            StartFinale();
            return;
        }

        ++_checkpoint;
        MoveToCheckpoint();
    }

    void EnterEvadeMode() override
    {
        if (!_started || _ended)
        {
            ScriptedAI::EnterEvadeMode();
            return;
        }

        // Back to the march instead of the summon point.
        me->CombatStop(true);
        if (_finale)
            return;
        if (_marching && !_holding)
            MoveToCheckpoint(false);  // resume the same leg; its stall timer keeps running
        else
            me->GetMotionMaster()->MoveIdle();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        // The leader cannot fall before the end of the battle.
        if (_leader && !_allowDeath && me->HealthBelowPctDamaged(30, damage))
            damage = 0;
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == GilneasBattle::SPELL_SHOOT_LIAM && _finale)
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    void StartFinale()
    {
        using namespace GilneasBattle;

        if (_finale)
            return;

        _finale = true;
        _marching = false;
        // Diagnostic for "Genn yelled LIAM NO before the finale": where and when the finale really starts.
        me->CombatStop(true);
        me->SetReactState(REACT_PASSIVE);

        Creature* sylvanas = me->FindNearestCreature(NPC_SYLVANAS_BATTLE, 150.0f);
        Creature* genn = me->FindNearestCreature(NPC_GENN_BATTLE, 150.0f);
        _sylvanasGuid = sylvanas ? sylvanas->GetGUID() : ObjectGuid::Empty;
        _gennGuid = genn ? genn->GetGUID() : ObjectGuid::Empty;

        for (ObjectGuid guid : _summons)
            if (Creature* militia = ObjectAccessor::GetCreature(*me, guid))
            {
                militia->CombatStop(true);
                militia->SetReactState(REACT_PASSIVE);
            }

        if (sylvanas)
        {
            sylvanas->AI()->DoAction(ACTION_START_FINALE);  // "Enough!", Banshee Queen's Wail, untargetable
            if (genn)
                genn->CombatStop(true);
        }

        _scheduler.Schedule(3s, [this](TaskContext /*context*/)
        {
            if (Creature* sylvanas = ObjectAccessor::GetCreature(*me, _sylvanasGuid))
                sylvanas->AI()->Talk(SAY_SYLVANAS_STUBBORN);
        });
        _scheduler.Schedule(5s, [this](TaskContext /*context*/)
        {
            // Liam throws himself in front of his father.
            Talk(SAY_LIAM_FATHER);
            Creature* genn = ObjectAccessor::GetCreature(*me, _gennGuid);
            Creature* sylvanas = ObjectAccessor::GetCreature(*me, _sylvanasGuid);
            if (genn && sylvanas)
            {
                float x = (genn->GetPositionX() + sylvanas->GetPositionX()) / 2.0f;
                float y = (genn->GetPositionY() + sylvanas->GetPositionY()) / 2.0f;
                me->GetMotionMaster()->MovePoint(POINT_FINALE_SHIELD, x, y, genn->GetPositionZ());
            }
        });
        _scheduler.Schedule(8s, [this](TaskContext /*context*/)
        {
            if (Creature* sylvanas = ObjectAccessor::GetCreature(*me, _sylvanasGuid))
            {
                sylvanas->SetFacingToObject(me);
                sylvanas->CastSpell(me, SPELL_SHOOT_LIAM, true);
            }
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
        });
        _scheduler.Schedule(10s, [this](TaskContext /*context*/)
        {
            if (Creature* sylvanas = ObjectAccessor::GetCreature(*me, _sylvanasGuid))
            {
                sylvanas->AI()->Talk(SAY_SYLVANAS_WASTE);
                sylvanas->GetMotionMaster()->MovePoint(0, SylvanasFleePos);
                sylvanas->DespawnOrUnsummon(6000);  // static spawn: back on the DB respawn timer
            }
            if (Creature* genn = ObjectAccessor::GetCreature(*me, _gennGuid))
                genn->AI()->Talk(SAY_GENN_LIAM_NO);
        });
        _scheduler.Schedule(13s, [this](TaskContext /*context*/)
        {
            if (Creature* genn = ObjectAccessor::GetCreature(*me, _gennGuid))
            {
                genn->RemoveAurasDueToSpell(SPELL_GREYMANE_TRANSFORM_FX);
                genn->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            }
        });
        _scheduler.Schedule(17s, [this](TaskContext /*context*/)
        {
            if (Creature* genn = ObjectAccessor::GetCreature(*me, _gennGuid))
            {
                genn->SetFacingToObject(me);
                genn->CastSpell(genn, SPELL_KNEEL, true);
            }
            Talk(SAY_LIAM_WE_DID_IT);
        });
        _scheduler.Schedule(22s, [this](TaskContext /*context*/) { Talk(SAY_LIAM_TOOK_BACK); });
        _scheduler.Schedule(27s, [this](TaskContext /*context*/)
        {
            EndBattle(true);
            _allowDeath = true;
            me->Kill(me);
        });
        _scheduler.Schedule(60s, [this](TaskContext /*context*/)
        {
            if (Creature* genn = ObjectAccessor::GetCreature(*me, _gennGuid))
            {
                genn->RemoveAurasDueToSpell(SPELL_KNEEL);
                genn->AI()->EnterEvadeMode();
            }
        });
    }

    void EndBattle(bool victory)
    {
        using namespace GilneasBattle;

        if (_ended)
            return;
        _ended = true;
        _marching = false;

        if (victory)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 150.0f);
            for (Player* player : players)
                if (player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
                    player->KilledMonsterCredit(NPC_BATTLE_CREDIT);
        }

        if (victory)
        {
            for (ObjectGuid guid : _summons)
                if (Creature* summon = ObjectAccessor::GetCreature(*me, guid))
                    summon->DespawnOrUnsummon(5000);
            _summons.clear();
        }
        else
            _summons.DespawnAll();
        me->DespawnOrUnsummon(victory ? 60000 : 0);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_leader && !_ended)
            EndBattle(false);
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace GilneasBattle;

        _scheduler.Update(diff);

        if (_started && !_ended)
        {
            if (_marching || _finale)
                _battleMs += diff;
            if (_battleMs >= BattleTimeoutMs)
            {
                EndBattle(false);
                return;
            }

            if (_marching && !_finale)
            {
                if (_holding)
                {
                    _holdMs += diff;
                    _shoutMs += diff;
                    if (_shoutMs >= 15000 && me->isInCombat())
                    {
                        _shoutMs = urand(0, 6000);
                        Talk(SAY_LIAM_COMBAT);
                    }
                    if (HoldOver())
                    {
                        // Finish the current target before marching on (up to 30 s), not drop it mid-fight.
                        // Only the target he had when the hold ended, or respawns would keep him here.
                        if (!_finishing)
                        {
                            _finishing = true;
                            _finishMs = 0;
                            _finishGuid = me->getVictim() ? me->getVictim()->GetGUID() : ObjectGuid::Empty;
                        }
                        _finishMs += diff;
                        Unit* target = _finishGuid.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _finishGuid);
                        if (!target || !target->IsAlive() || _finishMs >= 30000)
                        {
                            _finishing = false;
                            AdvanceCheckpoint();
                        }
                    }
                }
                else
                {
                    _legMs += diff;
                    if (_legMs >= LegTimeoutMs)
                    {
                        // Stall guard: path blocked or kept in combat for too long.
                        me->CombatStop(true);
                        Position const& pos = Checkpoints[_checkpoint].Pos;
                        me->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), me->GetOrientation());
                        _scheduler.Schedule(1s, [this](TaskContext /*context*/) { ReachedCheckpoint(); });
                        _legMs = 0;
                    }
                    else if (me->isInCombat() && me->IsWithinDist2d(&Checkpoints[_checkpoint].Pos, 30.0f))
                    {
                        // Fighting right at the checkpoint (e.g. Gorerot stands on the jail point and hits him on
                        // the way in): count it as reached, or the arrival lines and the hold never start.
                        _scheduler.Schedule(1ms, [this](TaskContext /*context*/) { ReachedCheckpoint(); });
                        _legMs = 0;
                    }
                    else if (me->GetReactState() == REACT_PASSIVE && _legMs < LegTimeoutMs - 30000)
                    {
                        // Hit on the march: stop and fight back instead of running on with Forsaken at his back.
                        // When the fight ends EnterEvadeMode resumes the leg (passive again); the leg cap still
                        // bounds it, and in its last 30 s he just pushes through.
                        for (Unit* attacker : *me->getAttackers())
                            if (attacker->IsAlive() && me->IsWithinDistInMap(attacker, 8.0f))
                            {
                                me->SetReactState(REACT_AGGRESSIVE);
                                AttackStart(attacker);
                                break;
                            }
                    }
                }
            }
        }

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
    SummonList _summons;
    ObjectGuid _sylvanasGuid;
    ObjectGuid _gennGuid;
    ObjectGuid _crowleyGuid;
    GuidVector _cannonGuids;
    uint32 _battleMs = 0;
    uint32 _shoutMs = 0;
    uint32 _legMs = 0;
    uint32 _holdMs = 0;
    bool _finishing = false;
    uint32 _finishMs = 0;
    ObjectGuid _finishGuid;
    uint8 _checkpoint = 0;
    bool _leader = false;
    bool _started = false;
    bool _marching = false;
    bool _holding = false;
    bool _finale = false;
    bool _ended = false;
    bool _allowDeath = false;
};

// Horrid Abomination 36231 (14348 You Can't Take 'Em Alone): the keg sticks on its head, it stops, and after a
// moment the keg blows it apart; the player gets the credit at the explosion. After TC 4.3.4 gilneas_chapter_2.cpp.
struct npc_gilneas_horrid_abomination : public ScriptedAI
{
    enum
    {
        SPELL_KEG_PLACED                = 68555,
        SPELL_ABOMINATION_EXPLOSION     = 68560,
        SPELL_CIRCUMFERENCE_POISON      = 42266, // splashes and bones flying around the blast (TC 4.3.4)
        SPELL_CIRCUMFERENCE_BONE        = 42267,
        SPELL_CIRCUMFERENCE_BONE_2      = 42274,
        NPC_HORRID_ABOMINATION_CREDIT   = 36233,
        SAY_KEG_PLACED                  = 0,
    };

    npc_gilneas_horrid_abomination(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        _exploding = false;
        me->GetMotionMaster()->MoveRandom(6.0f);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_KEG_PLACED || _exploding || !caster)
            return;

        _exploding = true;
        ObjectGuid playerGuid = caster->GetCharmerOrOwnerOrSelf()->GetGUID();
        Talk(SAY_KEG_PLACED);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->Clear();
        me->StopMoving();

        _scheduler.Schedule(3s, [this, playerGuid](TaskContext /*context*/)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                player->KilledMonsterCredit(NPC_HORRID_ABOMINATION_CREDIT);
            me->RemoveAurasDueToSpell(SPELL_KEG_PLACED);
            for (uint8 i = 0; i < 11; ++i)
                DoCastSelf(SPELL_CIRCUMFERENCE_POISON, true);
            for (uint8 i = 0; i < 6; ++i)
                DoCastSelf(SPELL_CIRCUMFERENCE_BONE, true);
            for (uint8 i = 0; i < 4; ++i)
                DoCastSelf(SPELL_CIRCUMFERENCE_BONE_2, true);
            DoCastSelf(SPELL_ABOMINATION_EXPLOSION, true);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->DespawnOrUnsummon(5000);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (_exploding || !UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
    bool _exploding = false;
};

// Gorerot 38331 (jail, Military District): smashes the worgen until the catapults bring him down.
struct npc_gorerot : public ScriptedAI
{
    npc_gorerot(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        using namespace GilneasBattle;

        _scheduler.Schedule(6s, 9s, [this](TaskContext context)
        {
            DoCastVictim(SPELL_GOREROT_SMASH);
            context.Repeat(10s, 14s);
        });
        _scheduler.Schedule(12s, [this](TaskContext context)
        {
            DoCastAOE(SPELL_GOREROT_THUNDERCLAP);
            context.Repeat(15s, 20s);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _scheduler.Update(diff, [this] { DoMeleeAttackIfReady(); });
    }

private:
    TaskScheduler _scheduler;
};

// King Genn Greymane 38470, Lord Darius Crowley 38415, Lorna Crowley 38426 in the battle. Without a script they got
// the core's default AI, which plays the sniffed creature_text groups on their MinTimer in combat: Genn yelled
// "SYLVANAS!!" and "LIAM!! NO!!!" in a loop while the army was still at the jail, Darius repeated "He's too strong!"
// (EN/DE). Their lines come from Liam's script; this AI only fights.
struct npc_gilneas_battle_no_autotalk : public ScriptedAI
{
    npc_gilneas_battle_no_autotalk(Creature* creature) : ScriptedAI(creature) { }
};

// Admiral Nightwind 36616: quest 14434 "Rut'theran Village" ends the Gilneas chain with the passage to Teldrassil.
// Its quest_end_scripts (remove aura 76642, teleport to Rut'theran, the teleport row 139 times over) did not move the
// player, who was left on the ship in Gilneas. Done here on reward instead; the end script is cut to the aura row.
struct npc_admiral_nightwind_gilneas : public ScriptedAI
{
    npc_admiral_nightwind_gilneas(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != 14434 || player->GetMapId() != 654)
            return;

        player->RemoveAurasDueToSpell(76642);
        player->TeleportTo(1, 8287.74f, 983.735f, 12.8264f, 6.14469f);
    }
};

// Quest 24681 "They Have Allies, But So Do We": Orc Raider 37916, Orcish War Machine 37921, Wolfmaw Outrider 37938.
// The player shoots them from a Glaive Thrower far away; they could not reach it, evaded and came back at full
// health right after every hit. Two heals did that: the home movement's SetSpawnHealth() on arrival and the
// out-of-combat regeneration (max/1.2 per tick). On evade they now walk back with a plain point move (no home
// movement) and never regenerate; a respawn still brings them back at full health.
// (RegenHealth = 0 in the template is no option: SetSpawnHealth then uses creature.curhealth, 12 for these spawns.)
struct npc_gilneas_orc_invader : public ScriptedAI
{
    npc_gilneas_orc_invader(Creature* creature) : ScriptedAI(creature)
    {
        me->setRegeneratingHealth(false);
    }

    void Reset() override
    {
        me->setRegeneratingHealth(false);   // a respawn may reload it from the template
    }

    void EnterEvadeMode() override
    {
        me->CombatStop(true);
        me->DeleteThreatList();
        me->SetLootRecipient(nullptr);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(0, me->GetHomePosition());
    }
};

// Quest 24902 "The Hunt For Sylvanas": Tobias Mistmantle 38507, summoned by Lorna 38611 on accept. The SmartAI ran his
// route on fixed timers and leapt 65 yd onto the roofs at speed 20, so he "teleported" away and never waited. Same
// route (smart_scripts targets + waypoints 38507/385070/385071), but every marked step waits for a player on the quest
// within 25 yd (60 s cap so he can't hang), and the leaps are slower. The eavesdrop scene and the credit stay in the
// SmartAI of Sylvanas 38530 / Warhowl 38533 / Crenshaw 38537, summoned at the end like before.
namespace HuntForSylvanas
{
    enum
    {
        QUEST_HUNT_FOR_SYLVANAS = 24902,
        NPC_SYLVANAS_HUNT       = 38530,
        NPC_GENERAL_WARHOWL     = 38533,
        NPC_HIGH_EXECUTOR       = 38537,

        STEP_TALK               = 0,
        STEP_TALK_PLAYER        = 1,
        STEP_JUMP               = 2,
        STEP_MOVE               = 3,
        STEP_FINALE             = 4,

        POINT_STEP              = 1,
    };

    struct HuntStep
    {
        uint8 Type;
        Position Pos;
        int8 Talk;
        uint32 DelayMs;     // before the step
        bool WaitPlayer;    // a player on the quest must be close before the step runs
    };

    HuntStep const Steps[] =
    {
        { STEP_TALK,        { },                                  0, 4000, false }, // "Let us go at once."
        { STEP_TALK,        { },                                  1, 4000, false }, // "Follow Tobias ..." emote
        { STEP_TALK_PLAYER, { },                                  2, 4000, false }, // "Let's do our best not to be seen"
        { STEP_JUMP,        { -1590.24f, 1606.87f, 21.59f },     -1, 3000, true  },
        { STEP_JUMP,        { -1576.35f, 1627.63f, 20.64f },     -1, 1000, true  },
        { STEP_MOVE,        { -1555.59f, 1619.31f, 20.83f },     -1,  500, true  },
        { STEP_JUMP,        { -1538.74f, 1618.07f, 20.49f },     -1,  500, true  },
        { STEP_MOVE,        { -1514.53f, 1603.12f, 20.49f },     -1,  500, true  },
        { STEP_MOVE,        { -1504.51f, 1583.39f, 20.49f },     -1,    0, false },
        { STEP_MOVE,        { -1491.99f, 1576.42f, 20.49f },     -1,    0, false },
        { STEP_TALK_PLAYER, { },                                  5, 2000, true  }, // "Did you hear that, $n? ..."
        { STEP_MOVE,        { -1505.06f, 1582.71f, 20.49f },     -1, 3000, false },
        { STEP_MOVE,        { -1520.19f, 1582.69f, 26.27f },     -1,    0, false },
        { STEP_MOVE,        { -1534.11f, 1580.41f, 26.96f },     -1,    0, true  }, // up on the roofs
        { STEP_MOVE,        { -1550.85f, 1567.72f, 29.22f },     -1,    0, false },
        { STEP_MOVE,        { -1557.66f, 1567.85f, 29.20f },     -1,    0, false },
        { STEP_MOVE,        { -1566.24f, 1559.66f, 29.19f },     -1,    0, true  },
        { STEP_MOVE,        { -1566.93f, 1551.57f, 29.23f },     -1,    0, false },
        { STEP_MOVE,        { -1588.49f, 1529.09f, 29.23f },     -1,    0, false },
        { STEP_MOVE,        { -1593.30f, 1527.39f, 29.23f },     -1,    0, false },
        { STEP_MOVE,        { -1599.47f, 1528.52f, 29.24f },     -1,    0, false },
        { STEP_MOVE,        { -1610.49f, 1535.68f, 29.23f },     -1,    0, true  },
        { STEP_JUMP,        { -1613.60f, 1538.48f, 27.27f },     -1,  500, false },
        { STEP_FINALE,      { },                                  4,  500, false }, // "Quick! Hide in the water!"
    };

    Position const SummonPos[] =
    {
        { -1574.55f, 1542.17f, 29.21f, 3.893f },    // Sylvanas
        { -1571.86f, 1539.48f, 29.21f, 3.98f },     // General Warhowl
        { -1569.67f, 1537.31f, 29.219f, 3.92f },    // High Executor Crenshaw
    };

    uint32 const WaitCapMs = 60000;
    float const WaitRange = 25.0f;
}

struct npc_tobias_mistmantle_hunt : public ScriptedAI
{
    npc_tobias_mistmantle_hunt(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void TalkTo(int8 id)
    {
        Player* player = FindQuestPlayer(60.0f);
        Talk(uint8(id), player ? player->GetGUID() : ObjectGuid::Empty);
    }

    Player* FindQuestPlayer(float range) const
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, range);
        for (Player* player : players)
            if (player->GetQuestStatus(HuntForSylvanas::QUEST_HUNT_FOR_SYLVANAS) == QUEST_STATUS_INCOMPLETE)
                return player;
        return nullptr;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if ((type == POINT_MOTION_TYPE || type == EFFECT_MOTION_TYPE) && id == HuntForSylvanas::POINT_STEP && _moving)
        {
            _moving = false;
            NextStep();
        }
    }

    void NextStep()
    {
        ++_step;
        _delayMs = 0;
        _waitMs = 0;
    }

    void RunStep()
    {
        using namespace HuntForSylvanas;
        HuntStep const& step = Steps[_step];
        switch (step.Type)
        {
            case STEP_TALK:
                Talk(uint8(step.Talk));
                NextStep();
                break;
            case STEP_TALK_PLAYER:
                TalkTo(step.Talk);
                NextStep();
                break;
            case STEP_JUMP:
                _moving = true;
                me->GetMotionMaster()->MoveJump(step.Pos, 12.0f, 10.0f, POINT_STEP);
                break;
            case STEP_MOVE:
                _moving = true;
                me->SetWalk(false);
                me->GetMotionMaster()->MovePoint(POINT_STEP, step.Pos);
                break;
            case STEP_FINALE:
                TalkTo(step.Talk);
                me->SummonCreature(NPC_SYLVANAS_HUNT, SummonPos[0], TEMPSUMMON_TIMED_DESPAWN, 120000);
                me->SummonCreature(NPC_GENERAL_WARHOWL, SummonPos[1], TEMPSUMMON_TIMED_DESPAWN, 120000);
                me->SummonCreature(NPC_HIGH_EXECUTOR, SummonPos[2], TEMPSUMMON_TIMED_DESPAWN, 120000);
                me->DespawnOrUnsummon(150000);
                NextStep();
                break;
            default:
                NextStep();
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace HuntForSylvanas;

        if (_moving || _step >= uint8(sizeof(Steps) / sizeof(Steps[0])))
            return;

        HuntStep const& step = Steps[_step];
        if (_delayMs < step.DelayMs)
        {
            _delayMs += diff;
            return;
        }

        if (step.WaitPlayer)
        {
            _waitMs += diff;
            if (!FindQuestPlayer(WaitRange) && _waitMs < WaitCapMs)
                return;
        }

        RunStep();
    }

private:
    uint8 _step = 0;
    uint32 _delayMs = 0;
    uint32 _waitMs = 0;
    bool _moving = false;
};

// Lady Sylvanas Windrunner 38469 (static, Greymane Court): cannot be killed; at 25% (or on Liam's time cap) she
// wails and the finale runs - only while the battle Liam is near, otherwise she just stays above 25%.
struct npc_lady_sylvanas_gilneas : public ScriptedAI
{
    npc_lady_sylvanas_gilneas(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _finale = false;
        _requestFinale = false;
        _liamGuid.Clear();
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == GilneasBattle::GUID_BATTLE_LIAM)
        {
            _liamGuid = guid;
            // The fork template has UNIT_FLAG_IMMUNE_TO_PC (MoP 5.4.8: 0); players join the fight once Liam arrives.
            // The template flags come back with her respawn after the finale despawn.
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            // Template boss health (~843k) left level 10-13 players hitting her for the whole 2 min cap; retail is a
            // short scripted fight. 25% of this is reached in well under a minute by the army and a few players.
            // Her respawn after the finale despawn restores the template health.
            if (me->GetMaxHealth() > 60000)
            {
                me->SetMaxHealth(60000);
                me->SetFullHealth();
            }
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        using namespace GilneasBattle;

        if (_finale)
        {
            damage = 0;
            return;
        }

        if (!me->HealthBelowPctDamaged(25, damage))
            return;

        damage = 0;
        _requestFinale = true;  // handled in UpdateAI, not inside the damage callback
    }

    void DoAction(int32 action) override
    {
        using namespace GilneasBattle;

        if (action != ACTION_START_FINALE || _finale)
            return;

        _finale = true;
        me->CombatStop(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        Talk(SAY_SYLVANAS_ENOUGH);
        DoCastAOE(SPELL_BANSHEE_QUEENS_WAIL, true);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_requestFinale && !_finale)
        {
            _requestFinale = false;
            if (Creature* liam = ObjectAccessor::GetCreature(*me, _liamGuid))
                if (liam->IsAlive() && liam->IsAIEnabled)
                    liam->AI()->DoAction(GilneasBattle::ACTION_START_FINALE);
        }

        if (_finale || !UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _liamGuid;
    bool _finale = false;
    bool _requestFinale = false;
};

// Krennan Aranas 38553 (Livery Outpost): starts the battle, or sends late players to the army.
class npc_krennan_aranas_battle : public CreatureScript
{
public:
    npc_krennan_aranas_battle() : CreatureScript("npc_krennan_aranas_battle") { }

    struct npc_krennan_aranas_battleAI : public ScriptedAI
    {
        npc_krennan_aranas_battleAI(Creature* creature) : ScriptedAI(creature) { }

        Creature* GetBattleLiam() const
        {
            Creature* liam = ObjectAccessor::GetCreature(*me, _liamGuid);
            if (liam && liam->IsAlive() && liam->IsAIEnabled && liam->AI()->GetData(GilneasBattle::DATA_BATTLE_RUNNING))
                return liam;
            return nullptr;
        }

        uint32 GetData(uint32 type) const override
        {
            return type == GilneasBattle::DATA_BATTLE_RUNNING ? uint32(GetBattleLiam() != nullptr) : 0;
        }

        ObjectGuid GetGUID(int32 id) override
        {
            if (id == GilneasBattle::GUID_BATTLE_LIAM)
                if (Creature* liam = GetBattleLiam())
                    return liam->GetGUID();
            return ObjectGuid::Empty;
        }

        void DoAction(int32 action) override
        {
            using namespace GilneasBattle;

            if (action == ACTION_START_BATTLE)
            {
                if (GetBattleLiam())
                    return;
                if (TempSummon* liam = me->SummonCreature(NPC_PRINCE_LIAM_BATTLE, LiamStartPos, TEMPSUMMON_MANUAL_DESPAWN))
                {
                    liam->SetPhaseMask(PHASEMASK_BATTLE, true);
                    _liamGuid = liam->GetGUID();
                    liam->AI()->DoAction(ACTION_START_BATTLE);
                }
            }
            else if (action == ACTION_RESET_BATTLE)
            {
                if (Creature* liam = ObjectAccessor::GetCreature(*me, _liamGuid))
                    liam->AI()->DoAction(ACTION_RESET_BATTLE);
                _liamGuid.Clear();
            }
        }

    private:
        ObjectGuid _liamGuid;
    };

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        using namespace GilneasBattle;

        player->PlayerTalkClass->ClearMenus();
        if (creature->isQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
        {
            bool running = creature->AI()->GetData(DATA_BATTLE_RUNNING) != 0;
            player->ADD_GOSSIP_ITEM_DB(GOSSIP_MENU_KRENNAN_BATTLE, 0, GOSSIP_SENDER_MAIN, running ? GOSSIP_ACTION_JOIN_BATTLE : GOSSIP_ACTION_START_BATTLE);
        }

        if (player->isGameMaster())
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, "(GM) Reset the Battle for Gilneas City", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_GM_RESET);

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        using namespace GilneasBattle;

        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        switch (action)
        {
            case GOSSIP_ACTION_START_BATTLE:
                creature->AI()->DoAction(ACTION_START_BATTLE);
                break;
            case GOSSIP_ACTION_JOIN_BATTLE:
                if (Creature* liam = ObjectAccessor::GetCreature(*creature, creature->AI()->GetGUID(GUID_BATTLE_LIAM)))
                    player->NearTeleportTo(liam->GetPositionX(), liam->GetPositionY(), liam->GetPositionZ(), liam->GetOrientation());
                break;
            case GOSSIP_ACTION_GM_RESET:
                if (player->isGameMaster())
                    creature->AI()->DoAction(ACTION_RESET_BATTLE);
                break;
            default:
                break;
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_krennan_aranas_battleAI(creature);
    }
};


/*######
## 26706 "Endgame" (Keel Harbor): Tobias Mistmantle signals, the player rides a hippogryph to the Horde gunship,
## Lorna Crowley leads the boarding, killing Korm Bonegrind (or the explosives going off 45 s after the furnace
## beat) launches the wyverns: 81779 gives the 43729 credit and seats the player on the wyvern 43713, which flies
## back to Keel Harbor. The gunship is transport 204423 parked at the end of TaxiPath 2337; the scene rides it as
## static passengers (spawn map 749, SQL 2026_11_18_15), as on retail. World positions below are the parked ship's.
## Ported from LoA-Pandaria-Playerbots zone_gilneas.cpp (itself after ShatterCore gilneas_chapter_4.cpp).
######*/

#include "CreatureTextMgr.h"
#include "Transport.h"
#include "MoveSpline.h"

namespace GilneasEndgame
{
    enum
    {
        QUEST_ENDGAME                   = 26706,
        NPC_ENDGAME_HIPPOGRYPH_FLIGHT   = 43751,
        NPC_TOBIAS_MISTMANTLE_ENDGAME   = 43749,
        NPC_FINALE_CREDIT               = 43729,
        NPC_KORM_BONEGRIND              = 43567,
        NPC_GUNSHIP_GRUNT               = 42141,
        NPC_WORGEN_WARRIOR_SHIP         = 43651,
        NPC_GILNEAN_SHARPSHOOTER        = 43703,
        NPC_GUNSHIP_NAVIGATOR           = 43767,
        NPC_LORNA_CROWLEY_SHIP          = 43566,
        SPELL_SUMMON_WYVERN_RIDE        = 81779,   // summon 43713 (vehicle) + KILL_CREDIT 43729

        SAY_TOBIAS_WAIT                 = 0,       // random waiting line
        SAY_TOBIAS_GO                   = 1,       // "Hop on a hippogryph, now's our chance!"
        SAY_TOBIAS_GO_2                 = 2,       // "Time to go!"

        // Lorna 43566: group 3 holds sniffed EN/DE rows, so the script uses groups 10-17.
        SAY_LORNA_RAFTERS               = 10,
        SAY_LORNA_RAPPEL                = 11,
        SAY_LORNA_HANDS_UP              = 12,
        SAY_LORNA_DOWNSTAIRS            = 13,
        SAY_LORNA_FURNACE               = 14,
        SAY_LORNA_BIG_ORC               = 15,
        SAY_LORNA_WYVERNS               = 16,
        SAY_LORNA_ATTACK                = 17,
        SAY_NAVIGATOR_DABU              = 0,

        DATA_TOBIAS_SIGNAL              = 1,
    };

    // Transport 204423 parked: origin (-1441.75, 3216.00, 51.54), orientation 2.19326. Deck heights are its local Z.
    float const GunshipZ  = 51.54f;
    float const TopDeckZ  = GunshipZ + 84.8f;   // Lorna's platform, the 204428 ropes
    float const MainDeckZ = GunshipZ + 34.8f;   // the "rafters" under the ropes

    // Keel Harbor -> above the gunship deck. The Pandaria (4.3.4 terrain) heights ran through the Stoneclaw cliffs of
    // the post-earthquake terrain, so the path climbs first and crosses the coast at ~200.
    G3D::Vector3 const OutboundPath[] =
    {
        { -1298.0f,  2140.0f,   40.0f   },
        { -1260.0f,  2220.0f,  120.0f   },
        { -1200.0f,  2400.0f,  190.0f   },
        { -1220.0f,  2680.0f,  210.0f   },
        { -1371.0f,  3040.16f, 205.0f   },
        { -1441.58f, 3218.98f, 148.09f  },
        { -1441.42f, 3221.44f, TopDeckZ + 1.0f },   // touch down on the balcony (nothing above it in the model)
    };
    G3D::Vector3 const HippogryphDepartPath[] =
    {
        { -1504.49f, 3284.37f, 63.58f },
        { -1545.20f, 3275.59f, 63.58f },
    };

    // Wyvern loop off the ship, then the escape to Keel Harbor.
    G3D::Vector3 const WyvernLoopPath[] =
    {
        { -1480.57f, 3131.03f, 71.64f },
        { -1499.50f, 3118.15f, 80.22f },
        { -1516.49f, 3130.53f, 80.72f },
        { -1561.03f, 3180.82f, 98.94f },
    };
    G3D::Vector3 const WyvernEscapePath[] =
    {
        { -1480.0f,  2800.0f,  210.0f  },
        { -1360.0f,  2350.0f,  190.0f  },
        { -1290.0f,  2150.0f,  140.0f  },
        { -1315.28f, 2030.00f,  63.73f },
        { -1322.00f, 2085.00f,  26.00f },
        { -1304.00f, 2127.00f,   6.40f },   // in front of Lorna 43727 (quest ender) on the Keel Harbor shore
    };
    Position const WyvernEjectPos = { -1304.00f, 2127.00f, 6.20f, 0.47f };

    // Rope-bottom marks on the mid ("rafters") level.
    Position const SquadMidLevelPos[] =
    {
        { -1431.45f, 3233.40f, 86.40f, 2.19f },
        { -1436.08f, 3230.25f, 86.19f, 2.19f },
        { -1459.35f, 3214.30f, 86.28f, 2.19f },
        { -1461.64f, 3214.79f, 86.37f, 2.19f },
    };

    // A passenger keeps its place on the ship as a transport offset: a plain teleport would be undone by the next
    // passenger position update.
    static void TeleportOnShip(Creature* creature, Position const& pos)
    {
        if (Transport* ship = creature->GetTransport())
        {
            float x, y, z, o;
            pos.GetPosition(x, y, z, o);
            ship->CalculatePassengerOffset(x, y, z, &o);
            creature->m_movementInfo.transport.Pos.Relocate(x, y, z, o);
        }
        creature->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    }

    // Lorna's way through the ship, transport-local, on the boards of the model (walkable links checked on the
    // collision mesh; the balcony has none to the main deck, hence the ropes).
    G3D::Vector3 const LornaDeckSpot = { 9.5f, 0.5f, 34.8f };                // main deck under the balcony
    G3D::Vector3 const LornaCabinPath[] =                                    // into the captain's cabin
    {
        { 16.5f, 0.5f, 35.0f }, { 28.5f, 0.5f, 31.9f }, { 40.5f, 0.5f, 30.2f }, { 46.5f, 0.5f, 30.2f },
    };
    G3D::Vector3 const LornaFurnacePath[] =                                  // back over the deck, port stairs down
    {
        { 40.5f, 0.5f, 30.2f }, { 28.5f, 0.5f, 31.9f }, { 16.5f, 0.5f, 35.0f }, { 4.5f, 0.5f, 34.4f },
        { -6.5f, -0.5f, 34.8f }, { -7.5f, -11.5f, 34.0f }, { -7.5f, -17.5f, 34.1f }, { -11.5f, -19.5f, 32.0f },
        { -23.5f, -19.5f, 24.6f }, { -35.5f, -19.5f, 18.4f }, { -40.5f, -18.5f, 16.7f }, { -42.5f, -14.5f, 14.6f },
        { -41.5f, -9.5f, 12.4f },
    };
    G3D::Vector3 const LornaFurnaceSpot = { -41.5f, -9.5f, 12.4f };
    // Her two escorts (Worgen Warriors): beside her on the deck and in the cabin, either side of her at the furnace.
    G3D::Vector3 const EscortDeckSpot[2]    = { { 11.5f, -2.5f, 34.7f }, { 11.5f, 3.5f, 34.7f } };
    G3D::Vector3 const EscortCabinShift[2]  = { { -2.0f, -3.0f, 0.0f }, { -2.0f, 3.0f, 0.0f } };
    G3D::Vector3 const EscortFurnaceSpot[2] = { { -39.5f, -7.5f, 12.0f }, { -43.5f, -7.5f, 12.4f } };

    // Teleport a passenger to a transport-local spot.
    static void TeleportOnShipLocal(Creature* creature, G3D::Vector3 const& spot, float localOrientation)
    {
        Transport* ship = creature->GetTransport();
        if (!ship)
            return;
        float x = spot.x, y = spot.y, z = spot.z, o = localOrientation;
        creature->m_movementInfo.transport.Pos.Relocate(x, y, z, o);
        ship->CalculatePassengerPosition(x, y, z, &o);
        creature->NearTeleportTo(x, y, z, o);
    }

    // Run a passenger along transport-local points (straight segments). Returns the duration in ms.
    template <size_t N>
    static uint32 MoveOnShip(Creature* creature, G3D::Vector3 const (&points)[N], G3D::Vector3 const& shift = G3D::Vector3::zero(), G3D::Vector3 const* last = nullptr, float velocity = 0.0f)
    {
        Transport* ship = creature->GetTransport();
        if (!ship)
            return 0;
        Movement::PointsArray path;
        path.reserve(N + 1);
        path.emplace_back(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
        for (size_t i = 0; i < N; ++i)
        {
            G3D::Vector3 point = (last && i + 1 == N) ? *last : points[i] + shift;
            ship->CalculatePassengerPosition(point.x, point.y, point.z);
            path.push_back(point);
        }
        Movement::MoveSplineInit init(*creature);
        init.MovebyPath(path);       // world points: the init turns them into transport offsets
        init.SetUncompressed();
        init.SetWalk(false);
        if (velocity > 0.0f)
            init.SetVelocity(velocity);
        return uint32(init.Launch());
    }

    static bool HasQuestPlayerNear(WorldObject const* source, float range)
    {
        std::list<Player*> players;
        source->GetPlayerListInGrid(players, range);
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(QUEST_ENDGAME) == QUEST_STATUS_INCOMPLETE)
                return true;
        return false;
    }
}

// Tobias Mistmantle 43749 at Keel Harbor: waits ~60 s (waiting lines), signals, keeps the window open ~60 s.
struct npc_tobias_mistmantle_endgame : public ScriptedAI
{
    npc_tobias_mistmantle_endgame(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _signal = false;
        _scheduler.CancelAll();
        ScheduleWait();
    }

    void ScheduleWait()
    {
        using namespace GilneasEndgame;

        _scheduler.Schedule(20s, [this](TaskContext context)
        {
            if (HasQuestPlayerNear(me, 40.0f))
                Talk(SAY_TOBIAS_WAIT);
            if (context.GetRepeatCounter() < 2)
                context.Repeat(20s);
            else
                _scheduler.Schedule(1s, [this](TaskContext /*context*/) { Signal(); });
        });
    }

    void Signal()
    {
        using namespace GilneasEndgame;

        _signal = true;
        Talk(SAY_TOBIAS_GO);
        _scheduler.Schedule(5s, [this](TaskContext /*context*/) { Talk(SAY_TOBIAS_GO_2); });
        _scheduler.Schedule(60s, [this](TaskContext /*context*/)
        {
            _signal = false;
            ScheduleWait();
        });
    }

    uint32 GetData(uint32 type) const override
    {
        return type == GilneasEndgame::DATA_TOBIAS_SIGNAL ? uint32(_signal) : 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    bool _signal = false;
};

// Hippogryph 43747 (gossip): mounts a 26706 player on the flight hippogryph 43751 once Tobias has signalled.
class npc_hippogryph_endgame : public CreatureScript
{
public:
    npc_hippogryph_endgame() : CreatureScript("npc_hippogryph_endgame") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        using namespace GilneasEndgame;

        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        if (player->GetQuestStatus(QUEST_ENDGAME) != QUEST_STATUS_INCOMPLETE || player->GetVehicle())
            return true;

        if (Creature* tobias = creature->FindNearestCreature(NPC_TOBIAS_MISTMANTLE_ENDGAME, 60.0f))
        {
            if (tobias->IsAIEnabled && !tobias->AI()->GetData(DATA_TOBIAS_SIGNAL))
            {
                tobias->AI()->Talk(SAY_TOBIAS_WAIT, player->GetGUID());
                return true;
            }
        }

        if (Creature* flight = player->SummonCreature(NPC_ENDGAME_HIPPOGRYPH_FLIGHT, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), creature->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
        {
            player->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
            player->EnterVehicle(flight);
        }
        return true;
    }
};

// Hippogryph 43751 (vehicle 641): flies the rider to the gunship and drops them on the top deck.
// The seat can control the vehicle, so OnCharmed is kept from swapping the AI and client control is dropped.
struct npc_hippogryph : public ScriptedAI
{
    npc_hippogryph(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }
    void OnCharmed(bool /*apply*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        using namespace GilneasEndgame;

        if (!who || !who->IsPlayer())
            return;

        if (!apply)
        {
            // off the mount, at the end or halfway: the player moves on his own again
            who->ToPlayer()->SetClientControl(who, true);
            if (!_landed)
                me->DespawnOrUnsummon(1000);
            return;
        }

        if (who->ToPlayer()->GetQuestStatus(QUEST_ENDGAME) != QUEST_STATUS_INCOMPLETE)
        {
            _scheduler.Schedule(100ms, [this](TaskContext /*context*/)
            {
                if (Vehicle* kit = me->GetVehicleKit())
                    kit->RemoveAllPassengers();
                me->DespawnOrUnsummon(1000);
            });
            return;
        }

        _riderGuid = who->GetGUID();
        who->ToPlayer()->SetClientControl(me, false);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_RUN, 3.0f, true);
        me->SetSpeed(MOVE_FLIGHT, 3.0f, true);
        _scheduler.Schedule(1500ms, [this](TaskContext /*context*/)
        {
            uint32 duration = GilneasMoveSpline(me, OutboundPath, false, true, false);
            _scheduler.Schedule(Milliseconds(duration), [this](TaskContext /*context*/) { Land(); });
        });
    }

    void Land()
    {
        using namespace GilneasEndgame;

        _landed = true;
        Player* rider = ObjectAccessor::GetPlayer(*me, _riderGuid);
        if (Vehicle* kit = me->GetVehicleKit())
            kit->RemoveAllPassengers();

        // The seat exit leaves the client hanging beside the balloon, and a world-coordinate teleport lands it one
        // deck lower. Board the ship (found through its passenger Lorna) and place the rider on the balcony boards
        // in the transport's frame: local 4.2 -3.4, boards at 84.71.
        // PassengerBoarded took the control away for the flight: without this the client keeps steering the
        // hippogryph and the server drops the player's own movement (stale position, "out of range" in melee).
        if (rider)
            rider->SetClientControl(rider, true);

        if (rider)
            if (Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY_SHIP, 100.0f))
                if (Transport* ship = lorna->GetTransport())
                {
                    float x = 4.2f, y = -3.4f, z = 85.4f, o = 0.16f;
                    ship->AddPassenger(rider);
                    rider->m_movementInfo.transport.Pos.Relocate(x, y, z, o);
                    ship->CalculatePassengerPosition(x, y, z, &o);
                    rider->NearTeleportTo(x, y, z, o);
                }

        _scheduler.Schedule(1s, [this](TaskContext /*context*/)
        {
            me->DespawnOrUnsummon(GilneasMoveSpline(me, HippogryphDepartPath, false, true, false) + 1000);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _riderGuid;
    bool _landed = false;
};

// Lorna Crowley 43566 on the gunship's top deck: the boarding timeline. Armed by a 26706 player on the deck (or at
// the furnace after a relog); Korm Bonegrind 43567 is released at the furnace beat, his death or the explosion 45 s
// later launches the wyverns, the event re-arms 123 s later. Lorna stays out of the fight.
struct npc_lorna_crowley_endgame : public ScriptedAI
{
    enum
    {
        EVENT_ENDGAME_ATTACK = 1,
        EVENT_ENDGAME_RAFTERS,
        EVENT_ENDGAME_RAPPEL,
        EVENT_ENDGAME_DESCEND,
        EVENT_ENDGAME_TO_CABIN,
        EVENT_ENDGAME_TO_FURNACE,
        EVENT_ENDGAME_ESCORT_ENGAGE,
        EVENT_ENDGAME_HANDS_UP,
        EVENT_ENDGAME_DABU,
        EVENT_ENDGAME_DOWNSTAIRS,
        EVENT_ENDGAME_FURNACE,
        EVENT_ENDGAME_BIG_ORC,
        EVENT_ENDGAME_KORM_POLL,
        EVENT_ENDGAME_EXPLOSION,
        EVENT_ENDGAME_WYVERN_YELL,
        EVENT_ENDGAME_LAUNCH,
        EVENT_ENDGAME_RESET,
    };

    npc_lorna_crowley_endgame(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);   // her shots need valid targets among the grunts
        // An evade must not restart a running boarding.
        if (_running)
            return;
        _events.Reset();
        _armTimer = 2000;
        _kormGuid.Clear();
        _abandonedPolls = 0;
    }

    void AttackStart(Unit* /*who*/) override { }
    void MoveInLineOfSight(Unit* /*who*/) override { }

    void UpdateAI(uint32 diff) override
    {
        using namespace GilneasEndgame;

        if (_armTimer <= diff)
        {
            _armTimer = 2000;
            // Korm comes out only at the furnace beat (also after his respawn)
            if (!_kormReleased)
                if (Creature* korm = me->FindNearestCreature(NPC_KORM_BONEGRIND, 250.0f))
                    if (korm->IsVisible())
                        korm->SetVisible(false);
            if (!_running)
            {
                if (HasQuestPlayerNear(me, 40.0f))
                    Arm();
                else if (Creature* korm = me->FindNearestCreature(NPC_KORM_BONEGRIND, 250.0f))
                    if (HasQuestPlayerNear(korm, 40.0f))
                        ArmAtFurnace();
            }
        }
        else
            _armTimer -= diff;

        // Lorna shoots at the grunts around her (spell 6660 Shoot: a real hit in the combat log). Grunts may hit her
        // back, so she is topped up every shot: the timeline must not lose her.
        if (_running)
        {
            if (_shotTimer <= diff)
            {
                _shotTimer = 2500;
                me->SetFullHealth();
                if (me->movespline->Finalized() && !me->HasUnitState(UNIT_STATE_CASTING))
                    if (Creature* grunt = FindNearestGruntInBand(me, me->GetPositionZ() - 6.0f, me->GetPositionZ() + 6.0f))
                        if (me->IsWithinDist(grunt, 30.0f))
                        {
                            me->SetSheath(SHEATH_STATE_RANGED);     // her gun 52528 sits in the ranged slot
                            me->SetFacingToObject(grunt);
                            me->CastSpell(grunt, 6660, false);
                        }
            }
            else
                _shotTimer -= diff;
        }

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENDGAME_ATTACK:
                    Talk(SAY_LORNA_ATTACK);
                    EngageDeckWave(TopDeckZ - 1.0f, TopDeckZ + 11.0f);
                    break;
                case EVENT_ENDGAME_RAFTERS:
                    Talk(SAY_LORNA_RAFTERS);
                    break;
                case EVENT_ENDGAME_RAPPEL:
                    Talk(SAY_LORNA_RAPPEL);
                    break;
                case EVENT_ENDGAME_DESCEND:
                    SquadDescend();
                    TeleportOnShipLocal(me, LornaDeckSpot, 0.0f);   // down the rope with her squad
                    PickEscorts();
                    break;
                case EVENT_ENDGAME_TO_CABIN:
                    // explicit run speeds: without one the spline went at walking pace and she came 30 s late
                    MoveOnShip(me, LornaCabinPath, G3D::Vector3::zero(), nullptr, 7.0f);   // "Hands up": in on the admiral
                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* escort = GetEscort(i))
                            MoveOnShip(escort, LornaCabinPath, EscortCabinShift[i], nullptr, 7.0f);
                    break;
                case EVENT_ENDGAME_TO_FURNACE:
                    MoveOnShip(me, LornaFurnacePath, G3D::Vector3::zero(), nullptr, 8.0f);   // "follow me downstairs"
                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* escort = GetEscort(i))
                            MoveOnShip(escort, LornaFurnacePath, G3D::Vector3::zero(), &EscortFurnaceSpot[i], i ? 7.0f : 7.5f);
                    break;
                case EVENT_ENDGAME_ESCORT_ENGAGE:                   // down at the furnace: the escorts hold the grunts
                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* escort = GetEscort(i))
                        {
                            escort->SetReactState(REACT_AGGRESSIVE);
                            if (Creature* grunt = FindNearestGruntInBand(escort, escort->GetPositionZ() - 6.0f, escort->GetPositionZ() + 6.0f))
                                if (escort->IsAIEnabled)
                                    escort->AI()->AttackStart(grunt);
                        }
                    break;
                case EVENT_ENDGAME_HANDS_UP:
                    Talk(SAY_LORNA_HANDS_UP);
                    break;
                case EVENT_ENDGAME_DABU:
                    if (Creature* navigator = me->FindNearestCreature(NPC_GUNSHIP_NAVIGATOR, 100.0f))
                        SayToBoarders(navigator, SAY_NAVIGATOR_DABU);
                    break;
                case EVENT_ENDGAME_DOWNSTAIRS:
                    Talk(SAY_LORNA_DOWNSTAIRS);
                    break;
                case EVENT_ENDGAME_FURNACE:
                    SayToBoarders(me, SAY_LORNA_FURNACE);
                    ActivateKorm();
                    _events.ScheduleEvent(EVENT_ENDGAME_KORM_POLL, 2s);
                    _events.ScheduleEvent(EVENT_ENDGAME_EXPLOSION, 45s);
                    break;
                case EVENT_ENDGAME_BIG_ORC:
                    SayToBoarders(me, SAY_LORNA_BIG_ORC);
                    break;
                case EVENT_ENDGAME_KORM_POLL:
                    if (IsKormDead())
                        BeginEscape();
                    else
                    {
                        // Korm went home after killing the player or evading: release him again.
                        if (Creature* korm = ObjectAccessor::GetCreature(*me, _kormGuid))
                            if (korm->IsAlive() && !korm->isInCombat() && !korm->IsInEvadeMode())
                                ReleaseKorm(korm);

                        // Nobody left to kill Korm for ~3 minutes: reset.
                        if (HasQuestPlayerNear(me, 250.0f))
                            _abandonedPolls = 0;
                        else if (++_abandonedPolls >= 90)
                        {
                            ResetEvent();
                            break;
                        }
                        _events.ScheduleEvent(EVENT_ENDGAME_KORM_POLL, 2s);
                    }
                    break;
                case EVENT_ENDGAME_EXPLOSION:
                    BeginEscape();
                    break;
                case EVENT_ENDGAME_WYVERN_YELL:
                    Talk(SAY_LORNA_WYVERNS);
                    break;
                case EVENT_ENDGAME_LAUNCH:
                    LaunchWyverns();
                    break;
                case EVENT_ENDGAME_RESET:
                    ResetEvent();
                    break;
                default:
                    break;
            }
        }
    }

private:
    void Arm()
    {
        _running = true;
        _kormGuid.Clear();
        _events.Reset();
        _events.ScheduleEvent(EVENT_ENDGAME_ATTACK, 2100ms);
        _events.ScheduleEvent(EVENT_ENDGAME_RAFTERS, 63700ms);
        _events.ScheduleEvent(EVENT_ENDGAME_RAPPEL, 79900ms);
        _events.ScheduleEvent(EVENT_ENDGAME_DESCEND, 94000ms);
        _events.ScheduleEvent(EVENT_ENDGAME_TO_CABIN, 104000ms);
        _events.ScheduleEvent(EVENT_ENDGAME_TO_FURNACE, 130000ms);
        _events.ScheduleEvent(EVENT_ENDGAME_ESCORT_ENGAGE, 152000ms);
        _events.ScheduleEvent(EVENT_ENDGAME_HANDS_UP, 115600ms);
        _events.ScheduleEvent(EVENT_ENDGAME_DABU, 119600ms);
        _events.ScheduleEvent(EVENT_ENDGAME_DOWNSTAIRS, 126900ms);
        _events.ScheduleEvent(EVENT_ENDGAME_FURNACE, 172300ms);
        _events.ScheduleEvent(EVENT_ENDGAME_BIG_ORC, 183600ms);
    }

    // A player who comes back already at the furnace (relog/restart mid-boarding) resumes at the furnace beat.
    void ArmAtFurnace()
    {
        _running = true;
        _kormGuid.Clear();
        _events.Reset();
        GilneasEndgame::TeleportOnShipLocal(me, GilneasEndgame::LornaFurnaceSpot, 0.0f);
        _events.ScheduleEvent(EVENT_ENDGAME_FURNACE, 2s);
        _events.ScheduleEvent(EVENT_ENDGAME_BIG_ORC, 13300ms);
    }

    // Say-type lines must reach players below on the rafters and in the furnace room, not just 40 yd.
    void SayToBoarders(Creature* speaker, uint8 group)
    {
        sCreatureTextMgr->SendChat(speaker, group, ObjectGuid::Empty, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_AREA);
    }

    void GetSquad(std::list<Creature*>& squad, float radius) const
    {
        me->GetCreatureListWithEntryInGrid(squad, GilneasEndgame::NPC_WORGEN_WARRIOR_SHIP, radius);
        me->GetCreatureListWithEntryInGridAppend(squad, GilneasEndgame::NPC_GILNEAN_SHARPSHOOTER, radius);
    }

    Creature* FindNearestGruntInBand(WorldObject* from, float minZ, float maxZ) const
    {
        Creature* nearest = nullptr;
        std::list<Creature*> grunts;
        me->GetCreatureListWithEntryInGrid(grunts, GilneasEndgame::NPC_GUNSHIP_GRUNT, 120.0f);
        for (Creature* grunt : grunts)
        {
            if (!grunt->IsAlive() || grunt->GetPositionZ() < minZ || grunt->GetPositionZ() > maxZ)
                continue;
            if (!nearest || from->GetExactDist(grunt) < from->GetExactDist(nearest))
                nearest = grunt;
        }
        return nearest;
    }

    void EngageDeckWave(float minZ, float maxZ)
    {
        std::list<Creature*> squad;
        GetSquad(squad, 50.0f);
        for (Creature* member : squad)
        {
            if (!member->IsAlive() || member->isInCombat() || member->GetPositionZ() < minZ || !member->IsAIEnabled)
                continue;
            if (Creature* grunt = FindNearestGruntInBand(member, minZ, maxZ))
                member->AI()->AttackStart(grunt);
        }
    }

    // Cosmetic rappel of up to four warriors to the rafters.
    void SquadDescend()
    {
        using namespace GilneasEndgame;

        std::list<Creature*> warriors;
        me->GetCreatureListWithEntryInGrid(warriors, NPC_WORGEN_WARRIOR_SHIP, 60.0f);
        size_t slot = 0;
        for (Creature* warrior : warriors)
        {
            if (slot >= sizeof(SquadMidLevelPos) / sizeof(SquadMidLevelPos[0]))
                break;
            if (!warrior->IsAlive() || warrior->GetPositionZ() < TopDeckZ - 9.0f)
                continue;
            warrior->AttackStop();
            warrior->CombatStop(true);
            Position const& pos = SquadMidLevelPos[slot];
            TeleportOnShip(warrior, pos);
            if (Creature* grunt = FindNearestGruntInBand(warrior, MainDeckZ - 9.0f, MainDeckZ + 11.0f))
                if (warrior->IsAIEnabled)
                    warrior->AI()->AttackStart(grunt);
            ++slot;
        }
    }

    // The two Worgen Warriors nearest to Lorna on the main deck go with her: passive while they run, so a grunt on
    // the way cannot pull them off the route.
    void PickEscorts()
    {
        using namespace GilneasEndgame;

        std::list<Creature*> warriors;
        me->GetCreatureListWithEntryInGrid(warriors, NPC_WORGEN_WARRIOR_SHIP, 40.0f);
        warriors.remove_if([this](Creature* warrior) { return !warrior->IsAlive() || std::fabs(warrior->GetPositionZ() - me->GetPositionZ()) > 6.0f; });
        warriors.sort([this](Creature* a, Creature* b) { return me->GetExactDist(a) < me->GetExactDist(b); });
        uint8 slot = 0;
        for (Creature* warrior : warriors)
        {
            if (slot >= 2)
                break;
            warrior->AttackStop();
            warrior->CombatStop(true);
            warrior->SetReactState(REACT_PASSIVE);
            TeleportOnShipLocal(warrior, EscortDeckSpot[slot], 0.0f);
            _escorts[slot++] = warrior->GetGUID();
        }
    }

    Creature* GetEscort(uint8 slot) const
    {
        Creature* escort = _escorts[slot].IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, _escorts[slot]);
        return escort && escort->IsAlive() ? escort : nullptr;
    }

    // Korm's spawn keeps IMMUNE_TO_PC|IMMUNE_TO_NPC (creature.unit_flags 768) until this beat; a respawn restores it.
    // He stays hidden until then. The players and Lorna's two escorts are released on him.
    void ActivateKorm()
    {
        if (Creature* korm = me->FindNearestCreature(GilneasEndgame::NPC_KORM_BONEGRIND, 250.0f))
        {
            _kormGuid = korm->GetGUID();
            ReleaseKorm(korm);
        }
    }

    void ReleaseKorm(Creature* korm)
    {
        _kormReleased = true;
        korm->SetVisible(true);
        korm->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        korm->SetReactState(REACT_AGGRESSIVE);
        for (uint8 i = 0; i < 2; ++i)
            if (Creature* escort = GetEscort(i))
                if (escort->IsAIEnabled)
                {
                    escort->SetReactState(REACT_AGGRESSIVE);
                    escort->AI()->AttackStart(korm);
                }
        if (Player* target = korm->SelectNearestPlayer(60.0f))
            if (target->IsAlive() && target->GetQuestStatus(GilneasEndgame::QUEST_ENDGAME) == QUEST_STATUS_INCOMPLETE && korm->IsAIEnabled)
                korm->AI()->AttackStart(target);
    }

    bool IsKormDead()
    {
        if (_kormGuid.IsEmpty())
        {
            if (Creature* korm = me->FindNearestCreature(GilneasEndgame::NPC_KORM_BONEGRIND, 250.0f))
            {
                _kormGuid = korm->GetGUID();
                return !korm->IsAlive();
            }
            return true; // already killed and not yet respawned
        }
        Creature* korm = ObjectAccessor::GetCreature(*me, _kormGuid);
        return !korm || !korm->IsAlive();
    }

    // Korm is sized for the boarding party; a lone quest-level player may not kill him, so the explosives go off
    // 45 s after the furnace beat anyway ("Just hold them off now!").
    void BeginEscape()
    {
        _events.CancelEvent(EVENT_ENDGAME_KORM_POLL);
        _events.CancelEvent(EVENT_ENDGAME_EXPLOSION);
        _abandonedPolls = 0;
        _events.ScheduleEvent(EVENT_ENDGAME_WYVERN_YELL, 750ms);
        _events.ScheduleEvent(EVENT_ENDGAME_LAUNCH, 3200ms);
        _events.ScheduleEvent(EVENT_ENDGAME_RESET, 123s);
    }

    // 81779 gives the credit, summons the wyvern and seats the caster.
    void LaunchWyverns()
    {
        using namespace GilneasEndgame;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 150.0f);
        for (Player* player : players)
        {
            if (!player->IsAlive() || player->GetQuestStatus(QUEST_ENDGAME) != QUEST_STATUS_INCOMPLETE)
                continue;
            if (!player->GetVehicle())
            {
                // Off the ship first: a summon of a transport passenger is created as a passenger itself, and the
                // client then shows the ride in the ship's frame (camera far away, no models).
                if (Transport* ship = player->GetTransport())
                    ship->RemovePassenger(player);
                player->CastSpell(player, SPELL_SUMMON_WYVERN_RIDE, true);
            }
            else
                player->KilledMonsterCredit(NPC_FINALE_CREDIT);
        }
    }

    void ResetEvent()
    {
        std::list<Creature*> squad;
        GetSquad(squad, 250.0f);
        for (Creature* member : squad)
        {
            if (!member->IsAlive())
                continue;
            member->AttackStop();
            member->CombatStop(true);
            member->SetReactState(REACT_AGGRESSIVE);
            GilneasEndgame::TeleportOnShip(member, member->GetHomePosition());
        }
        _escorts[0].Clear();
        _escorts[1].Clear();
        _kormReleased = false;
        // Lorna back to the balcony
        {
            float x, y, z, o;
            me->GetTransportHomePosition(x, y, z, o);
            GilneasEndgame::TeleportOnShipLocal(me, G3D::Vector3(x, y, z), o);
        }
        _events.Reset();
        _kormGuid.Clear();
        _abandonedPolls = 0;
        _running = false; // grunts and Korm come back through their respawn timers
    }

    EventMap _events;
    bool _running = false;
    uint32 _armTimer = 2000;
    uint32 _shotTimer = 2500;
    bool _kormReleased = false;
    ObjectGuid _escorts[2];
    uint32 _abandonedPolls = 0;
    ObjectGuid _kormGuid;
};

// Rope 204428 on the gunship's top deck: the ship model has no walkable link from the top deck to the rafters, and
// the DBC rope chain (81425 -> 81422) has no rope-vehicle movement, so a click moves the player to the rope-bottom
// mark under that rope. Other ropes keep the default use.
class go_gilneas_gunship_rope : public GameObjectScript
{
public:
    go_gilneas_gunship_rope() : GameObjectScript("go_gilneas_gunship_rope") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        using namespace GilneasEndgame;

        if (go->GetMapId() != 654 || go->GetPositionZ() < TopDeckZ - 9.0f)
            return false;

        if (!player->IsAlive() || player->GetVehicle())
            return true;

        Position const* bottom = nullptr;
        for (Position const& pos : SquadMidLevelPos)
            if (!bottom || go->GetExactDist2dSq(&pos) < go->GetExactDist2dSq(bottom))
                bottom = &pos;
        // The script replaces the default use, so play the rope's own activation here, and slide the player down
        // to the mark instead of an instant teleport (a passenger's spline runs in the ship's frame).
        go->UseDoorOrButton(5);
        Movement::MoveSplineInit init(*player);
        init.MoveTo(bottom->GetPositionX(), bottom->GetPositionY(), bottom->GetPositionZ() + 0.5f, false);
        init.SetVelocity(18.0f);
        init.Launch();
        return true;
    }
};

// Wyvern 43713 (vehicle 983, summoned and ridden through 81779): loop off the ship, then back to Keel Harbor.
struct npc_wyvern_endgame : public ScriptedAI
{
    npc_wyvern_endgame(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        // 81779 is cast on the gunship, so the summon is created as a passenger of that transport and its flight
        // would be read in the ship's frame (camera far from the model). It leaves the ship before the client sees it.
        if (Transport* ship = me->GetTransport())
            ship->RemovePassenger(me);
    }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }
    void OnCharmed(bool /*apply*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        using namespace GilneasEndgame;

        if (!who || !who->IsPlayer())
            return;

        if (!apply)
        {
            // off the mount, at the end or halfway: the player moves on his own again
            who->ToPlayer()->SetClientControl(who, true);
            if (!_arrived)
                me->DespawnOrUnsummon(2000);
            return;
        }

        if (!_riderGuid.IsEmpty())
            return;

        _riderGuid = who->GetGUID();
        who->ToPlayer()->SetClientControl(me, false);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_RUN, 16.0f / 7.0f, true);
        me->SetSpeed(MOVE_FLIGHT, 16.0f / 7.0f, true);
        _scheduler.Schedule(2s, [this](TaskContext /*context*/)
        {
            uint32 duration = GilneasMoveSpline(me, WyvernLoopPath, false, true, false);
            _scheduler.Schedule(Milliseconds(duration), [this](TaskContext /*context*/)
            {
                me->SetSpeed(MOVE_RUN, 24.0f / 7.0f, true);
                me->SetSpeed(MOVE_FLIGHT, 24.0f / 7.0f, true);
                uint32 escape = GilneasMoveSpline(me, WyvernEscapePath, false, true, false);
                _scheduler.Schedule(Milliseconds(escape), [this](TaskContext /*context*/) { Arrive(); });
            });
        });
    }

    void Arrive()
    {
        using namespace GilneasEndgame;

        _arrived = true;
        Player* rider = ObjectAccessor::GetPlayer(*me, _riderGuid);
        if (Vehicle* kit = me->GetVehicleKit())
            kit->RemoveAllPassengers();
        if (rider)
        {
            rider->SetClientControl(rider, true);   // as for the hippogryph
            rider->NearTeleportTo(WyvernEjectPos.GetPositionX(), WyvernEjectPos.GetPositionY(), WyvernEjectPos.GetPositionZ(), WyvernEjectPos.GetOrientation());
        }
        me->DespawnOrUnsummon(2000);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _riderGuid;
    bool _arrived = false;
};

void AddSC_gilneas()
{
    new npc_gilneas_city_guard_phase1();
    new npc_prince_liam_greymane_phase1();
    new npc_gilneas_city_guard_phase2();
    new npc_prince_liam_greymane_phase2();
    new npc_gwen_armstead_p2();
    new npc_rampaging_worgen();
    new npc_rampaging_worgen2();
    new go_merchant_square_door();
    new npc_sergeant_cleese();
    new npc_frightened_citizen();
    new npc_gilnean_royal_guard();
    new npc_mariam_spellwalker();
    new npc_sean_dempsey();
    new npc_lord_darius_crowley_c1();
    new npc_worgen_runt_c1();
    new npc_worgen_alpha_c1();
    new npc_worgen_runt_c2();
    new npc_worgen_alpha_c2();
    new npc_josiah_avery_p2();
    new npc_josiah_avery_trigger();
    new npc_lorna_crowley();
    new npc_lorna_crowley_p4();
    new npc_gilnean_mastiff();
    new npc_bloodfang_lurker();
    new npc_king_genn_greymane_p4();
    new npc_gilneas_city_guard_p8();
    new npc_afflicted_gilnean_p8();
    new npc_lord_darius_crowley_c2();
    new npc_lord_darius_crowley_c3();
    new npc_king_genn_greymane_c2();
    new npc_crowley_horse();
    new spell_keg_placed();
    new npc_greymane_horse();
    new npc_krennan_aranas_c2();
    new npc_lord_godfrey_p4_8();
    new npc_commandeered_cannon();
    new npc_gilneas_city_guard_cannons();
    new npc_forsaken_catapult_duskhaven();
    new npc_forsaken_machinist_duskhaven();
    new spell_gilneas_catapult_launch();
    new spell_gilneas_catapult_fiery_boulder();
    new npc_bloodfang_stalker_c1();
    new npc_gilnean_crow();
    new npc_captured_riding_bat();
    RegisterCreatureAI(npc_gilneas_children);
    RegisterCreatureAI(npc_drowning_watchman);
    RegisterCreatureAI(npc_lucius_the_cruel);
    RegisterCreatureAI(npc_grandma_wahl_worgen);
    new npc_stagecoach_carriage_exodus();
    new npc_stagecoach_harness();
    RegisterCreatureAI(npc_crash_survivor);
    RegisterCreatureAI(npc_koroth_the_hillbreaker);
    RegisterGameObjectAI(go_koroth_banner);
    RegisterCreatureAI(npc_forsaken_column_gilneas);
    RegisterCreatureAI(npc_koroth_against_forsaken);
    RegisterCreatureAI(npc_prince_liam_greymane_marsh);
    RegisterCreatureAI(npc_king_genn_tempests_reach);
    RegisterCreatureAI(npc_lord_godfrey_tempests_reach);
    RegisterCreatureAI(npc_taldoren_tracker);
    RegisterCreatureAI(npc_tobias_mistmantle_cabin);
    RegisterSpellScript(spell_gilneas_horn_of_taldoren);
    RegisterCreatureAI(npc_stout_mountain_horse);
    new npc_krennan_aranas_battle();
    RegisterCreatureAI(npc_prince_liam_greymane_gilneas);
    RegisterCreatureAI(npc_gilnean_militia_battle);
    RegisterCreatureAI(npc_lady_sylvanas_gilneas);
    RegisterCreatureAI(npc_gilneas_battle_no_autotalk);
    RegisterCreatureAI(npc_tobias_mistmantle_hunt);
    RegisterCreatureAI(npc_gilneas_orc_invader);
    RegisterCreatureAI(npc_admiral_nightwind_gilneas);
    RegisterCreatureAI(npc_gorerot);
    RegisterCreatureAI(npc_gilneas_horrid_abomination);
    RegisterCreatureAI(npc_tobias_mistmantle_endgame);
    new npc_hippogryph_endgame();
    RegisterCreatureAI(npc_hippogryph);
    RegisterCreatureAI(npc_lorna_crowley_endgame);
    new go_gilneas_gunship_rope();
    RegisterCreatureAI(npc_wyvern_endgame);
}
