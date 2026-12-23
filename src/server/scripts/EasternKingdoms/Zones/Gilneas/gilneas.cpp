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
#include "MoveSpline.h"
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

/*######
## npc_captured_riding_bat (38540, quest 24920 "Slowing the Inevitable")
## Flies round and round over the invading Forsaken. Brings its rider back to Greymane Court as soon as the quest is complete,
## or when he uses Fly Back.
######*/

namespace GilneasRidingBat
{
    enum
    {
        QUEST_SLOWING_THE_INEVITABLE    = 24920,
        SPELL_FLY_BACK                  = 72849,
    };

    G3D::Vector3 const TakeOffPath[] =
    {
        { -1663.25f, 1621.88f, 25.9617f }, { -1637.62f, 1617.24f, 33.1561f }, { -1595.77f, 1606.17f, 44.0728f },
        { -1545.93f, 1598.31f, 44.0728f }
    };

    G3D::Vector3 const LoopPath[] =
    {
        { -1448.48f, 1587.66f, 44.0728f }, { -1395.73f, 1615.54f, 44.0728f }, { -1319.31f, 1680.96f, 44.0728f },
        { -1241.32f, 1747.77f, 53.7625f }, { -1186.81f, 1708.94f, 53.7625f }, { -1107.87f, 1646.18f, 53.7625f },
        { -1056.33f, 1608.78f, 53.7625f }, { -984.186f, 1623.41f, 64.9014f }, { -960.571f, 1668.05f, 69.8459f },
        { -919.264f, 1708.54f, 90.7070f }, { -859.622f, 1700.19f, 90.7070f }, { -864.622f, 1626.05f, 90.7070f },
        { -887.007f, 1510.62f, 90.7070f }, { -950.325f, 1506.31f, 82.3459f }, { -1025.24f, 1428.93f, 74.5125f },
        { -1077.82f, 1401.01f, 58.4569f }, { -1143.06f, 1407.38f, 51.0402f }, { -1197.04f, 1471.48f, 47.3458f },
        { -1269.99f, 1510.73f, 47.3458f }, { -1352.62f, 1566.73f, 47.3458f }, { -1379.91f, 1681.13f, 47.3458f },
        { -1304.02f, 1763.34f, 54.0402f }, { -1277.79f, 1762.72f, 55.9569f }, { -1304.24f, 1650.36f, 64.7608f },
        { -1410.29f, 1638.58f, 44.0728f }
    };

    // from the wall of the city to the court: joined at the first point still ahead
    G3D::Vector3 const ReturnPath[] =
    {
        { -1410.29f, 1638.58f, 44.0728f }, { -1491.44f, 1632.97f, 34.0000f }, { -1578.61f, 1633.11f, 32.0797f },
        { -1621.25f, 1625.79f, 29.6630f }, { -1637.11f, 1616.46f, 28.7186f }, { -1657.57f, 1619.93f, 25.3575f },
        { -1665.67f, 1630.52f, 25.3575f }
    };

    G3D::Vector3 const LandingPoint = { -1667.73f, 1662.47f, 22.6075f };
    Position const DismountPos = { -1664.50f, 1657.00f, 20.60f, 5.70f };

    float constexpr LoopSpeed   = 12.0f;
    float constexpr ReturnSpeed = 24.0f;
}

struct npc_captured_riding_bat : public ScriptedAI
{
    npc_captured_riding_bat(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }
    void OnCharmed(bool /*apply*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        Player* player = who ? who->ToPlayer() : nullptr;
        if (!player)
            return;

        if (!apply)
        {
            // off the bat, at the end or halfway: the player moves on his own again
            player->SetClientControl(player, true);
            if (!_landed)
                me->DespawnOrUnsummon(2000);
            return;
        }

        if (!_riderGuid.IsEmpty())
            return;

        _riderGuid = player->GetGUID();
        // a druid rides as himself, not as a cat or a bear
        if (player->getClass() == CLASS_DRUID)
            player->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);

        player->SetClientControl(me, false);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        _nextFlightMs = 1500;
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == GilneasRidingBat::SPELL_FLY_BACK)
            FlyBack();
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace GilneasRidingBat;

        if (_riderGuid.IsEmpty() || _landed)
            return;

        if (_nextFlightMs > diff)
            _nextFlightMs -= diff;
        else if (_returning)
        {
            Land();
            return;
        }
        else
            FlyAround();

        if (_returning || !_tookOff)
            return;

        if (_questMs > diff)
        {
            _questMs -= diff;
            return;
        }

        _questMs = 500;
        Player* rider = ObjectAccessor::GetPlayer(*me, _riderGuid);
        if (rider && rider->GetQuestStatus(QUEST_SLOWING_THE_INEVITABLE) == QUEST_STATUS_COMPLETE)
            FlyBack();
    }

private:
    uint32 Fly(std::vector<G3D::Vector3> const& points, float speed)
    {
        Movement::PointsArray path;
        path.reserve(points.size() + 1);
        path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        path.insert(path.end(), points.begin(), points.end());

        Movement::MoveSplineInit init(*me);
        init.MovebyPath(path);
        init.SetUncompressed();
        init.SetSmooth();
        init.SetFly();
        init.SetVelocity(speed);
        return std::max<uint32>(uint32(init.Launch()), 1);
    }

    void FlyAround()
    {
        using namespace GilneasRidingBat;

        std::vector<G3D::Vector3> points;
        if (!_tookOff)
            points.assign(std::begin(TakeOffPath), std::end(TakeOffPath));
        points.insert(points.end(), std::begin(LoopPath), std::end(LoopPath));
        _tookOff = true;
        _nextFlightMs = Fly(points, LoopSpeed);
    }

    void FlyBack()
    {
        using namespace GilneasRidingBat;

        if (_returning || _riderGuid.IsEmpty())
            return;

        _returning = true;
        std::vector<G3D::Vector3> points;
        for (G3D::Vector3 const& point : ReturnPath)
            if (point.x < me->GetPositionX() - 15.0f)
                points.push_back(point);
        points.push_back(LandingPoint);
        _nextFlightMs = Fly(points, ReturnSpeed);
    }

    void Land()
    {
        using namespace GilneasRidingBat;

        _landed = true;
        Player* rider = ObjectAccessor::GetPlayer(*me, _riderGuid);
        if (Vehicle* kit = me->GetVehicleKit())
            kit->RemoveAllPassengers();
        if (rider)
        {
            rider->SetClientControl(rider, true);
            rider->NearTeleportTo(DismountPos.GetPositionX(), DismountPos.GetPositionY(), DismountPos.GetPositionZ(), DismountPos.GetOrientation());
        }
        me->DespawnOrUnsummon(2000);
    }

    ObjectGuid _riderGuid;
    uint32 _nextFlightMs = 0;
    uint32 _questMs = 500;
    bool _tookOff = false;
    bool _returning = false;
    bool _landed = false;
};

/*######
## npc_forsaken_catapult_invasion (38287)
## The invading Forsaken bombard the walls and the streets of Gilneas City.
######*/

struct npc_forsaken_catapult_invasion : public ScriptedAI
{
    npc_forsaken_catapult_invasion(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        // a siege engine: it neither turns nor runs after anybody
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* /*who*/) override { }

    // read by spell_gilneas_catapult_fiery_boulder
    ObjectGuid GetGUID(int32 /*id*/) override { return _impactGuid; }

    void UpdateAI(uint32 diff) override
    {
        if (me->isInCombat())
            UpdateVictim();

        // the city lies to the west: those just landed, or turned another way, do not shoot
        if (std::cos(me->GetOrientation()) > -0.5f)
            return;

        if (_fireMs > diff)
        {
            _fireMs -= diff;
            return;
        }

        _fireMs = urand(6000, 12000);
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 200.0f);
        if (!players.empty())
            Fire();
    }

private:
    void Fire()
    {
        // the first ranks reach the city, those behind them shoot as far as the spell goes (200 yards)
        float const angle = me->GetOrientation() + frand(-0.2f, 0.2f);
        float const dist = me->GetPositionX() < -1200.0f ? frand(90.0f, 180.0f) : frand(130.0f, 190.0f);
        float const x = me->GetPositionX() + dist * std::cos(angle);
        float const y = me->GetPositionY() + dist * std::sin(angle);
        float const z = me->GetMap()->GetHeight(me->GetPhases(), x, y, me->GetPositionZ() + 60.0f, true, 150.0f);
        if (z <= INVALID_HEIGHT)
            return;

        if (TempSummon* impact = me->SummonCreature(NPC_CATAPULT_IMPACT_TRIGGER, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 7000))
        {
            _impactGuid = impact->GetGUID();
            me->CastSpell(impact, SPELL_CATAPULT_FIERY_BOULDER, true);
        }
    }

    ObjectGuid _impactGuid;
    uint32 _fireMs = urand(1000, 10000);
};

/*######
## npc_gilneas_tunnel_vermin (37889, 37891, 37892, quest 24678 "Knee-Deep")
## The rats, spiders and maggots of the tunnel beneath Gilneas City bite whoever comes close and slow him down.
## The Half-Burnt Torch scares them away and frees its bearer.
######*/

struct npc_gilneas_tunnel_vermin : public ScriptedAI
{
    enum
    {
        NPC_UNDERGROUND_SPIDER = 37891,
        SPELL_SWING_TORCH   = 70631,
        SPELL_DAZED         = 1604,
        SPELL_STICKY_WEB    = 50295,    // 10% slower, up to five times
        FLEE_TIME           = 6000,
        SPOOKED_TIME        = 9000,
    };

    npc_gilneas_tunnel_vermin(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        // the core makes every critter passive: it would let go of its prey at once
        me->SetReactState(REACT_AGGRESSIVE);
        _hasBitten = false;
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType damageType) override
    {
        if (damage && damageType == DIRECT_DAMAGE && victim->IsPlayer())
            _hasBitten = true;  // the slow is cast in UpdateAI, not inside the damage callback
    }

    void JustRespawned() override
    {
        _spookedMs = 0;
        ScriptedAI::JustRespawned();
    }

    void AttackStart(Unit* who) override
    {
        if (!_spookedMs)
            ScriptedAI::AttackStart(who);
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_SWING_TORCH || !me->IsAlive())
            return;

        me->CombatStop(true);
        me->DeleteThreatList();
        _hasBitten = false;
        caster->RemoveAurasDueToSpell(SPELL_DAZED);
        caster->RemoveAurasDueToSpell(SPELL_STICKY_WEB);
        // already running: the next swings only keep it scared
        if (_spookedMs < SPOOKED_TIME - FLEE_TIME)
            me->GetMotionMaster()->MoveFleeing(caster, FLEE_TIME);
        _spookedMs = SPOOKED_TIME;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_spookedMs)
        {
            if (_spookedMs > diff)
            {
                _spookedMs -= diff;
                return;
            }

            _spookedMs = 0;
            EnterEvadeMode();
            return;
        }

        // the core never lets a critter start a fight by itself
        if (!me->getVictim() && !me->IsInEvadeMode())
        {
            if (_scanMs > diff)
                _scanMs -= diff;
            else
            {
                _scanMs = urand(800, 1500);
                if (Player* player = me->SelectNearestPlayerNotGM(8.0f))
                    if (me->IsValidAttackTarget(player) && me->IsWithinLOSInMap(player))
                    {
                        me->SetReactState(REACT_AGGRESSIVE);
                        AttackStart(player);
                    }
            }
        }

        if (!UpdateVictim())
            return;

        if (_hasBitten)
        {
            _hasBitten = false;
            if (me->GetEntry() == NPC_UNDERGROUND_SPIDER)
                DoCastVictim(SPELL_STICKY_WEB, true);
            else if (roll_chance_i(35))
                DoCastVictim(SPELL_DAZED, true);
        }

        DoMeleeAttackIfReady();
    }

private:
    bool _hasBitten = false;
    uint32 _spookedMs = 0;
    uint32 _scanMs = urand(500, 1500);
};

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
## Quest 24904 "The Battle for Gilneas City". Prince Liam 38218 waits on horseback before his army, and speaks as soon as a
## player takes the quest from Lorna Crowley 37783, or comes to him with it. Speech, charge, Merchant Square, the bridge with Lorna Crowley's
## cannons, Gorerot at the barricade of Darius Crowley, then Greymane Court, where Liam takes the arrow meant for his father.
## Routes and pace are the retail ones, but the army waits for the players before each step (sniff published in ShatterCore, gilneas_chapter_4.cpp). Every player on the quest
## is followed by four Gilnean Militia. The soldiers of both sides fight without killing each other: Liam's own army, the
## cannons and the players clear the way. When the battle is already on, Krennan Aranas 38553 calls the player and sends him
## to the army.
######*/
namespace GilneasBattle
{
    enum
    {
        QUEST_THE_BATTLE_FOR_GILNEAS_CITY   = 24904,

        NPC_PRINCE_LIAM_BATTLE              = 38218,
        NPC_GILNEAN_MILITIA_BATTLE          = 38221,
        NPC_WORGEN_WARRIOR_BATTLE           = 38348,
        NPC_LORNA_CROWLEY_BATTLE            = 38426,
        NPC_GOREROT                         = 38331,
        NPC_DARIUS_CROWLEY_BATTLE           = 38415,
        NPC_SYLVANAS_BATTLE                 = 38469,
        NPC_GENN_BATTLE                     = 38470,
        NPC_SOULTETHERED_BANSHEE            = 38473,
        NPC_PRINCE_LIAM_DYING               = 38474,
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
        SPELL_BANSHEES_SHIELD               = 72112,
        SPELL_BANSHEE_QUEENS_WAIL           = 72113,
        // 72116 "Shoot Liam" shows a grey square instead of the arrow in the 7.3.5 client: the plain NPC "Shoot" does the visual.
        SPELL_SHOOT_ARROW                   = 6660,
        SPELL_GREYMANE_TRANSFORM_FX         = 86141,
        SPELL_KNEEL                         = 68442,
        SPELL_GOREROT_SMASH                 = 71774,
        SPELL_GOREROT_THUNDERCLAP           = 8078,
        SPELL_GUARDIAN_TITLE                = 24183,    // the client reads "<Player's Guardian>" from the creating spell

        SUMMON_PROPERTIES_GUARDIAN          = 61,
        PHASEMASK_BATTLE                    = 262144,
        GUARDIANS_PER_PLAYER                = 4,
        ARMY_WITH_LIAM                      = 4,
        ARMY_AT_THE_GATE                    = 4,
        SQUAD_SIZE                          = 2,

        // creature_text (Liam: groups 20+, his groups 1/3/4 hold old sniffed rows)
        SAY_LIAM_SPEECH_FIRST               = 20,       // 20..26 speech, 26 = "FOR GILNEAS!!!"
        SAY_LIAM_SPEECH_LAST                = 26,
        SAY_LIAM_ATTACK                     = 27,
        SAY_LIAM_PUSH_BACK                  = 28,
        SAY_LIAM_ABOMINATIONS               = 29,
        SAY_LIAM_LORNA                      = 30,
        SAY_LIAM_CROWLEY_AHEAD              = 31,
        SAY_LIAM_COMBAT                     = 35,       // "Your time is up, Forsaken scum!" / "Gilneas will prevail!"
        SAY_KRENNAN_JOIN                    = 0,
        SAY_LORNA_CANNONS                   = 0,
        SAY_GOREROT_CRUSH                   = 1,        // group 0 holds EN+DE sniffed rows
        SAY_CROWLEY_CATAPULTS               = 0,
        SAY_CROWLEY_JOIN_FATHER             = 1,
        SAY_GENN_BLOCK_RETREAT              = 0,
        SAY_GENN_SYLVANAS                   = 1,
        SAY_GENN_LIAM_NO                    = 2,
        SAY_SYLVANAS_ENOUGH                 = 0,
        SAY_SYLVANAS_STUBBORN               = 1,
        SAY_SYLVANAS_WASTE                  = 2,
        SAY_DYING_LIAM_FATHER               = 0,
        SAY_DYING_LIAM_WE_DID_IT            = 1,
        SAY_DYING_LIAM_TOOK_BACK            = 2,

        ACTION_START_BATTLE                 = 1,
        ACTION_RESET_BATTLE                 = 2,
        ACTION_START_FINALE                 = 3,
        ACTION_GOREROT_LEAP                 = 4,
        ACTION_RESUME_AT_THE_BRIDGE         = 5,
        ACTION_RESUME_AT_THE_BARRICADE      = 6,
        ACTION_RESUME_AT_THE_COURT          = 7,

        DATA_BATTLE_RUNNING                 = 1,
        DATA_FOLLOWS                        = 2,
        DATA_QUEST_TAKEN                    = 3,
        DATA_KILLS                          = 4,
        GUID_BATTLE_LIAM                    = 1,
        GUID_BATTLE_LEADER                  = 2,

        POINT_GOREROT_LANDED                = 1,
        POINT_SQUAD_OBJECTIVE               = 2,
        POINT_COURT_RANK                    = 3,
    };

    G3D::Vector3 const PathGates[] =
    {
        { -1416.94f, 1288.90f, 36.47f }, { -1422.60f, 1314.04f, 36.47f }, { -1430.66f, 1342.41f, 35.37f }, { -1435.96f, 1363.55f, 35.56f },
        { -1438.50f, 1380.21f, 35.56f }, { -1443.68f, 1401.14f, 35.56f }, { -1465.55f, 1398.72f, 35.81f }, { -1478.80f, 1402.22f, 35.56f },
        { -1503.92f, 1415.79f, 35.56f }, { -1514.17f, 1419.01f, 35.40f },
    };
    G3D::Vector3 const PathSquare[] =
    {
        { -1541.94f, 1423.83f, 35.56f }, { -1551.21f, 1413.55f, 35.56f }, { -1551.90f, 1399.52f, 36.47f }, { -1553.29f, 1377.83f, 35.59f },
        { -1557.17f, 1358.55f, 35.56f }, { -1559.54f, 1335.53f, 35.56f },
    };
    G3D::Vector3 const PathStairs[] =
    {
        { -1568.49f, 1320.71f, 35.56f }, { -1577.70f, 1318.64f, 34.72f }, { -1596.12f, 1314.50f, 22.92f },
    };
    G3D::Vector3 const PathBridge[] =
    {
        { -1601.90f, 1313.41f, 19.53f }, { -1613.46f, 1311.24f, 18.86f }, { -1625.02f, 1309.07f, 20.43f }, { -1637.74f, 1307.63f, 19.66f },
        { -1677.19f, 1307.97f, 19.90f },
    };
    G3D::Vector3 const PathBarricade[] =
    {
        { -1689.63f, 1304.15f, 19.78f }, { -1713.93f, 1303.93f, 20.30f }, { -1748.51f, 1327.23f, 19.83f }, { -1757.68f, 1344.13f, 19.84f },
        { -1761.56f, 1366.13f, 19.75f }, { -1731.20f, 1390.25f, 20.54f }, { -1719.91f, 1398.67f, 21.67f },
    };
    G3D::Vector3 const PathCourt[] =
    {
        { -1730.76f, 1391.18f, 20.72f }, { -1752.71f, 1385.24f, 19.79f }, { -1779.39f, 1379.17f, 19.76f }, { -1788.88f, 1376.65f, 19.87f },
        { -1800.98f, 1393.22f, 19.77f }, { -1802.33f, 1408.17f, 19.86f }, { -1804.16f, 1423.31f, 19.68f }, { -1806.62f, 1446.45f, 19.00f },
        { -1807.79f, 1470.31f, 19.15f }, { -1808.11f, 1487.56f, 19.40f }, { -1804.74f, 1511.05f, 19.78f }, { -1800.13f, 1539.63f, 20.90f },
        { -1799.25f, 1545.64f, 23.10f }, { -1797.49f, 1557.66f, 22.90f }, { -1795.73f, 1569.68f, 20.49f }, { -1780.15f, 1606.23f, 20.48f },
        { -1755.51f, 1637.60f, 20.46f }, { -1748.92f, 1663.42f, 22.30f }, { -1757.84f, 1676.58f, 22.30f }, { -1762.71f, 1680.46f, 22.30f },
    };
    G3D::Vector3 const PathLorna[] =    // from the quay, up to the walls, then down to the head of the bridge
    {
        { -1562.30f, 1286.70f, 21.45f }, { -1569.80f, 1285.20f, 26.96f }, { -1575.80f, 1282.20f, 31.90f }, { -1581.80f, 1283.70f, 36.21f },
        { -1581.80f, 1306.20f, 36.10f }, { -1578.80f, 1312.20f, 34.20f }, { -1599.80f, 1312.20f, 20.65f },
    };
    G3D::Vector3 const PathGenn[] =
    {
        { -1741.66f, 1662.78f, 22.24f }, { -1709.61f, 1638.80f, 20.80f }, { -1699.16f, 1630.61f, 20.57f },
    };
    G3D::Vector3 const PathDyingLiam[] =
    {
        { -1684.20f, 1617.44f, 20.49f }, { -1680.27f, 1613.84f, 20.49f },
    };
    G3D::Vector3 const PathSylvanasFlees[] =
    {
        { -1636.61f, 1620.66f, 21.48f }, { -1631.11f, 1645.55f, 21.65f },
    };

    // Two soldiers for each, from the farthest group of Forsaken of Merchant Square to the nearest. The vanguard already fights
    // those at the back (creature spawns); those near the gate, which it leaves alone, come several times in the list.
    Position const SquadObjectives[] =
    {
        { -1543.7f, 1435.1f, 35.9f, 0.0f },
        { -1534.9f, 1421.8f, 35.6f, 0.0f },
        { -1551.1f, 1387.9f, 35.7f, 0.0f },
        { -1509.1f, 1423.6f, 35.6f, 0.0f },
        { -1547.7f, 1358.5f, 35.6f, 0.0f },
        { -1516.3f, 1401.6f, 35.6f, 0.0f },
        { -1478.1f, 1423.3f, 35.6f, 0.0f },
        { -1471.1f, 1416.7f, 35.6f, 0.0f },
        { -1442.6f, 1420.9f, 35.6f, 0.0f },
        { -1540.1f, 1324.6f, 35.6f, 0.0f },
        { -1502.9f, 1388.1f, 35.6f, 0.0f },
        { -1491.0f, 1397.7f, 35.6f, 0.0f },
        { -1401.7f, 1413.6f, 35.6f, 0.0f },
        { -1522.5f, 1350.6f, 36.0f, 0.0f },
        { -1436.9f, 1406.5f, 35.6f, 0.0f },
        { -1497.8f, 1370.2f, 35.6f, 0.0f },
        { -1445.6f, 1391.5f, 35.6f, 0.0f },
        { -1487.4f, 1338.8f, 35.6f, 0.0f },
        { -1487.4f, 1338.8f, 35.6f, 0.0f },
        { -1406.3f, 1374.1f, 35.6f, 0.0f },
        { -1476.2f, 1342.5f, 35.6f, 0.0f },
        { -1391.6f, 1362.8f, 36.4f, 0.0f },
        { -1434.6f, 1353.1f, 35.7f, 0.0f },
        { -1434.6f, 1353.1f, 35.7f, 0.0f },
    };

    // One soldier for each, among those who wait with King Genn at the gate of Greymane Court.
    Position const CourtObjectives[] =
    {
        { -1682.7f, 1595.1f, 20.6f, 0.0f },
        { -1687.4f, 1589.9f, 20.6f, 0.0f },
        { -1654.9f, 1621.8f, 20.6f, 0.0f },
        { -1662.7f, 1620.7f, 20.6f, 0.0f },
        { -1671.8f, 1702.3f, 20.6f, 0.0f },
        { -1672.1f, 1705.5f, 20.6f, 0.0f },
        { -1671.5f, 1618.6f, 20.6f, 0.0f },
        { -1673.2f, 1619.4f, 20.6f, 0.0f },
        { -1683.3f, 1607.1f, 20.6f, 0.0f },
        { -1685.5f, 1605.2f, 20.6f, 0.0f },
        { -1667.5f, 1649.8f, 20.6f, 0.0f },
        { -1783.3f, 1593.4f, 20.6f, 0.0f },
        { -1783.4f, 1601.6f, 20.6f, 0.0f },
        { -1677.0f, 1657.5f, 20.6f, 0.0f },
        { -1677.2f, 1654.7f, 20.6f, 0.0f },
        { -1683.4f, 1626.7f, 20.6f, 0.0f },
        { -1687.1f, 1625.3f, 20.6f, 0.0f },
        { -1687.6f, 1632.5f, 20.6f, 0.0f },
        { -1689.6f, 1628.5f, 20.6f, 0.0f },
        { -1704.1f, 1615.4f, 20.6f, 0.0f },
        { -1709.1f, 1616.0f, 20.7f, 0.0f },
        { -1712.6f, 1616.5f, 20.6f, 0.0f },
        { -1752.8f, 1627.6f, 20.6f, 0.0f },
        { -1727.9f, 1654.9f, 20.6f, 0.0f },
        { -1736.6f, 1661.2f, 20.6f, 0.0f },
        { -1738.7f, 1660.0f, 20.6f, 0.0f },
        { -1741.0f, 1655.6f, 20.6f, 0.0f },
    };

    // Where they stand in ranks once the court is clear, facing Lady Sylvanas, with an aisle for their king.
    float const CourtRankFacing = 5.58f;
    Position const CourtRanks[] =
    {
        { -1699.0f, 1624.2f, 20.6f, 5.58f },
        { -1693.8f, 1630.3f, 20.6f, 5.58f },
        { -1700.6f, 1622.3f, 20.6f, 5.58f },
        { -1692.2f, 1632.3f, 20.6f, 5.58f },
        { -1702.2f, 1620.4f, 20.6f, 5.58f },
        { -1690.6f, 1634.2f, 20.6f, 5.58f },
        { -1703.9f, 1618.5f, 20.6f, 5.58f },
        { -1689.0f, 1636.1f, 20.6f, 5.58f },
        { -1701.7f, 1626.5f, 20.6f, 5.58f },
        { -1696.5f, 1632.6f, 20.6f, 5.58f },
        { -1703.3f, 1624.6f, 20.6f, 5.58f },
        { -1694.9f, 1634.5f, 20.6f, 5.58f },
        { -1704.9f, 1622.7f, 20.6f, 5.58f },
        { -1693.3f, 1636.4f, 20.6f, 5.58f },
        { -1706.5f, 1620.8f, 20.6f, 5.58f },
        { -1691.7f, 1638.3f, 20.6f, 5.58f },
        { -1704.4f, 1628.8f, 20.6f, 5.58f },
        { -1699.2f, 1634.9f, 20.6f, 5.58f },
        { -1706.0f, 1626.8f, 20.6f, 5.58f },
        { -1697.6f, 1636.8f, 20.6f, 5.58f },
        { -1707.6f, 1624.9f, 20.6f, 5.58f },
        { -1709.2f, 1623.0f, 20.6f, 5.58f },
        { -1694.4f, 1640.6f, 20.6f, 5.58f },
        { -1707.0f, 1631.0f, 20.6f, 5.58f },
        { -1701.9f, 1637.1f, 20.6f, 5.58f },
        { -1708.6f, 1629.1f, 20.6f, 5.58f },
        { -1700.3f, 1639.0f, 20.6f, 5.58f },
        { -1710.3f, 1627.2f, 20.6f, 5.58f },
    };

    // One on the bridge, two before it: the player mans one and fires along the bridge at the Vile Abominations.
    Position const BridgeCannonPos[] =
    {
        { -1626.5f, 1314.0f, 21.0f, 3.05f },
        { -1612.5f, 1306.0f, 18.8f, 3.25f },
        { -1603.5f, 1317.5f, 19.0f, 2.95f },
    };
    // Those standing back from the bridge, drawn into the open.
    Position const AbominationWavePos[] =
    {
        { -1691.31f, 1323.97f, 18.21f, 0.0f }, { -1686.37f, 1325.34f, 17.36f, 0.0f }, { -1689.80f, 1328.62f, 16.19f, 0.0f },
        { -1737.03f, 1299.07f, 20.37f, 0.0f }, { -1729.96f, 1332.53f, 20.35f, 0.0f },
    };
    Position const AbominationWaveDest  = { -1637.74f, 1307.63f, 19.66f, 0.0f };
    Position const GorerotGroundPos     = { -1707.95f, 1415.44f, 21.67f, 3.89f };
    Position const GennFightPos         = { -1680.57f, 1613.74f, 20.49f, 0.0f };
    Position const GennKnockbackPos     = { -1685.19f, 1617.30f, 20.49f, 0.0f };
    Position const GennGriefPos         = { -1681.09f, 1614.42f, 20.49f, 0.0f };
    Position const DyingLiamRunPos      = { -1660.79f, 1620.83f, 20.49f, 0.0f };

    // The first point of a spline is overwritten by the place of the unit: it starts from there.
    template <size_t N>
    inline void MoveAlong(Creature* creature, G3D::Vector3 const (&path)[N])
    {
        std::vector<G3D::Vector3> points;
        points.emplace_back(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
        points.insert(points.end(), path, path + N);
        creature->SetWalk(false);
        creature->GetMotionMaster()->Clear();
        creature->GetMotionMaster()->MoveSmoothPath(0, points.data(), points.size(), false);
    }

    // The city is wider than what a search covers: Liam makes himself known here when he is spawned.
    static ObjectGuid BattleLiamGuid;

    inline Creature* GetBattleLiam(Creature* from)
    {
        Creature* liam = ObjectAccessor::GetCreature(*from, BattleLiamGuid);
        return liam && liam->IsAlive() && liam->IsAIEnabled ? liam : nullptr;
    }

    // The soldiers placed in the city keep the battle going around the players: they never bring each other down.
    inline bool IsSparringPartner(Unit* attacker)
    {
        Creature* soldier = attacker ? attacker->ToCreature() : nullptr;
        if (!soldier)
            return false;

        switch (soldier->GetEntry())
        {
            case NPC_GILNEAN_MILITIA_BATTLE:
                return !soldier->IsAIEnabled || !soldier->AI()->GetData(DATA_KILLS);
            case NPC_WORGEN_WARRIOR_BATTLE:
            case NPC_FORSAKEN_INFANTRY:
            case NPC_FORSAKEN_CROSSBOWMAN:
            case NPC_VILE_ABOMINATION:
            case NPC_SOULTETHERED_BANSHEE:
                return true;
            default:
                return false;
        }
    }
}

namespace GilneasBattle
{
    // The fights never end in the streets, but Greymane Court is cleared for good: a group coming back there, in the middle of the
    // last fight, kills the players. Liam calls the fallen back at the end, the half hour is only a safety net.
    inline void StayDown(Creature* fallen)
    {
        if (fallen->GetExactDist2d(-1700.0f, 1630.0f) > 120.0f)
            return;

        Creature* liam = GetBattleLiam(fallen);
        if (liam && liam->AI()->GetData(DATA_BATTLE_RUNNING))
            fallen->SetRespawnTime(30 * MINUTE);
    }
}

// Forsaken Infantry 38192, Forsaken Crossbowman 38210, Vile Abomination 38420, Worgen Warrior 38348.
struct npc_gilneas_battle_fighter : public ScriptedAI
{
    npc_gilneas_battle_fighter(Creature* creature) : ScriptedAI(creature) { }

    void AttackStart(Unit* who) override
    {
        if (who && me->Attack(who, !Shoots(who)))
            Chase(who);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!IsGilnean())
            GilneasBattle::StayDown(me);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (GilneasBattle::IsSparringPartner(attacker) && me->HealthBelowPctDamaged(80, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->getVictim())
        {
            // they stand still, nothing else would make them notice an enemy a few steps away
            if (_scanMs <= diff)
            {
                _scanMs = urand(1500, 3000);
                if (!me->IsInEvadeMode())
                    if (Unit* enemy = FindEnemy())
                        AttackStart(enemy);
            }
            else
                _scanMs -= diff;
        }
        else
        {
            HoldAggro(diff);
            HoldGround(diff);
        }

        if (!UpdateVictim())
            return;

        if (me->GetEntry() == GilneasBattle::NPC_FORSAKEN_CROSSBOWMAN && !me->IsWithinMeleeRange(me->getVictim()))
        {
            if (_shootMs <= diff)
            {
                _shootMs = urand(2300, 3500);
                DoCastVictim(GilneasBattle::SPELL_SHOOT_ARROW, true);
            }
            else
                _shootMs -= diff;
            return;
        }

        DoMeleeAttackIfReady();
    }

protected:
    bool IsGilnean() const
    {
        return me->GetEntry() == GilneasBattle::NPC_GILNEAN_MILITIA_BATTLE || me->GetEntry() == GilneasBattle::NPC_WORGEN_WARRIOR_BATTLE;
    }

    // Lady Sylvanas and the banshees who shield her are left to the players and their guardians.
    static bool IsForThePlayers(Unit* target)
    {
        return target->GetEntry() == GilneasBattle::NPC_SOULTETHERED_BANSHEE || target->GetEntry() == GilneasBattle::NPC_SYLVANAS_BATTLE;
    }

    bool Shoots(Unit* target) const
    {
        return me->GetEntry() == GilneasBattle::NPC_FORSAKEN_CROSSBOWMAN && !me->IsWithinDistInMap(target, 8.0f);
    }

    // From his own side, a little apart from the others: a plain chase stacks a whole group on one spot.
    void Chase(Unit* target)
    {
        if (Shoots(target))
            me->GetMotionMaster()->MoveChase(target, 20.0f);
        else
            me->GetMotionMaster()->MoveChase(target, 0.5f, target->GetRelativeAngle(me) + frand(-0.7f, 0.7f));
    }

    // Once at arm's length he stands and fights: two men who both keep looking for their place around the other never stop running.
    void HoldGround(uint32 diff)
    {
        if (_groundMs > diff)
        {
            _groundMs -= diff;
            return;
        }

        _groundMs = 400;
        Unit* target = me->getVictim();
        if (!target)
            return;

        bool const inReach = Shoots(target) ? me->IsWithinDistInMap(target, 24.0f) && me->IsWithinLOSInMap(target) : me->IsWithinMeleeRange(target);
        bool const chasing = me->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE;
        if (inReach && chasing)
        {
            me->GetMotionMaster()->Clear();
            me->StopMoving();
            me->SetFacingToObject(target);
        }
        else if (!inReach && !chasing)
            Chase(target);
    }

    // The soldiers before the players: these are only noticed from up close.
    virtual Unit* FindEnemy()
    {
        using namespace GilneasBattle;

        float const range = me->GetEntry() == NPC_FORSAKEN_CROSSBOWMAN ? 30.0f : 20.0f;
        Unit* enemy = me->SelectNearestTarget(range);
        if (!enemy || !enemy->IsPlayer() || IsGilnean())
            return enemy && IsForThePlayers(enemy) ? nullptr : enemy;

        for (uint32 entry : { uint32(NPC_GILNEAN_MILITIA_BATTLE), uint32(NPC_WORGEN_WARRIOR_BATTLE) })
            if (Creature* soldier = me->FindNearestCreature(entry, range))
                if (me->IsValidAttackTarget(soldier))
                    return soldier;
        return me->IsWithinDistInMap(enemy, 10.0f) ? enemy : nullptr;
    }

    // A player who hits the enemy of a Gilnean does not get it on his back.
    void HoldAggro(uint32 diff)
    {
        if (_threatMs > diff)
        {
            _threatMs -= diff;
            return;
        }

        _threatMs = 1000;
        if (IsGilnean())
            if (Creature* enemy = me->getVictim() ? me->getVictim()->ToCreature() : nullptr)
                enemy->AddThreat(me, 400.0f);
    }

    uint32 _scanMs = 1000;
    uint32 _shootMs = 500;
    uint32 _threatMs = 1000;
    uint32 _groundMs = 400;
};

// Gilnean Militia 38221: a soldier of the city, a man of Liam's army once the assault is given, or the guardian of a player.
struct npc_gilnean_militia_battle : public npc_gilneas_battle_fighter
{
    npc_gilnean_militia_battle(Creature* creature) : npc_gilneas_battle_fighter(creature) { }

    void JustRespawned() override
    {
        _leaderGuid.Clear();
        _rank = nullptr;
        _assaultMs = 0;
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        npc_gilneas_battle_fighter::JustRespawned();
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != GilneasBattle::GUID_BATTLE_LEADER)
            return;

        _leaderGuid = guid;
        _angle = frand(0.6f, 1.4f) * float(M_PI);
        _distance = guid.IsPlayer() ? frand(2.0f, 4.0f) : frand(3.0f, 11.0f);

        // a guardian of this level hits for about ten: these four clear the way of their player through the city
        if (guid.IsPlayer())
        {
            me->SetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, BASE_VALUE, me->GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, BASE_VALUE) + 22.0f);
            me->UpdateDamagePhysical(BASE_ATTACK);
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == GilneasBattle::DATA_KILLS)
            return uint32(!_leaderGuid.IsEmpty() || _rank);
        return type == GilneasBattle::DATA_FOLLOWS ? uint32(!_leaderGuid.IsEmpty()) : 0;
    }

    // Straight to the group of Forsaken given to the squad: nobody stops him on the way, or the first ones met would hold the
    // whole army at the gate.
    void Assault(Position const& objective, uint32 delayMs)
    {
        _objective = objective;
        _departMs = delayMs;
        _assaultMs = 60000;
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
    }

    // The men of the king clear the court of its Forsaken, then fall in.
    void StormTheCourt(Position const& objective, uint32 delayMs, Position const* rank)
    {
        Assault(objective, delayMs);
        _rank = rank;

        // about 800 health for each Forsaken: the court is taken in half a minute, not in an endless brawl like the streets
        me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 75.0f);
        me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 95.0f);
        me->UpdateDamagePhysical(BASE_ATTACK);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == GilneasBattle::POINT_SQUAD_OBJECTIVE && _assaultMs)
            _assaultMs = 1;
        else if (id == GilneasBattle::POINT_COURT_RANK)
            me->SetFacingTo(GilneasBattle::CourtRankFacing);
    }

    Unit* FindEnemy() override
    {
        using namespace GilneasBattle;

        if (!_rank)
            return npc_gilneas_battle_fighter::FindEnemy();

        Creature* nearest = nullptr;
        for (uint32 entry : { uint32(NPC_FORSAKEN_INFANTRY), uint32(NPC_FORSAKEN_CROSSBOWMAN) })
            if (Creature* enemy = me->FindNearestCreature(entry, 60.0f, true))
                if (enemy->GetExactDist2d(-1700.0f, 1630.0f) < 120.0f && me->IsValidAttackTarget(enemy) && (!nearest || me->GetDistance(enemy) < me->GetDistance(nearest)))
                    nearest = enemy;

        if (!nearest && !me->IsWithinDist2d(_rank->GetPositionX(), _rank->GetPositionY(), 2.0f))
        {
            me->SetHomePosition(*_rank);
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(POINT_COURT_RANK, *_rank);
        }
        return nearest;
    }

    void EnterEvadeMode() override
    {
        if (_leaderGuid.IsEmpty())
        {
            npc_gilneas_battle_fighter::EnterEvadeMode();
            return;
        }

        // no walk home: the next scan picks another enemy or falls back in behind the leader
        me->CombatStop(true);
        me->DeleteThreatList();
        _scanMs = 0;
    }

    void AttackStart(Unit* who) override
    {
        if (who && !_leaderGuid.IsPlayer() && IsForThePlayers(who))
            return;

        if (_leaderGuid.IsEmpty())
        {
            npc_gilneas_battle_fighter::AttackStart(who);
            return;
        }

        // each from his own side, or the whole army stacks on one spot
        if (who && me->Attack(who, true))
            Chase(who);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_assaultMs)
        {
            UpdateAssault(diff);
            return;
        }

        if (_leaderGuid.IsEmpty())
        {
            npc_gilneas_battle_fighter::UpdateAI(diff);
            return;
        }

        if (_scanMs <= diff)
        {
            _scanMs = 1000;
            Follow();
        }
        else
            _scanMs -= diff;

        HoldGround(diff);
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    void UpdateAssault(uint32 diff)
    {
        if (_departMs)
        {
            _departMs = _departMs > diff ? _departMs - diff : 0;
            if (!_departMs)
            {
                me->SetWalk(false);
                me->GetMotionMaster()->MovePoint(GilneasBattle::POINT_SQUAD_OBJECTIVE, _objective);
            }
            return;
        }

        _assaultMs = _assaultMs > diff ? _assaultMs - diff : 0;
        if (_assaultMs)
            return;

        me->SetHomePosition(_objective);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        _scanMs = 0;
    }

    void Follow()
    {
        Unit* leader = ObjectAccessor::GetUnit(*me, _leaderGuid);
        if (_leaderGuid.IsPlayer() && (!leader || leader->ToPlayer()->GetQuestStatus(GilneasBattle::QUEST_THE_BATTLE_FOR_GILNEAS_CITY) != QUEST_STATUS_INCOMPLETE))
        {
            me->DespawnOrUnsummon(3000);
            return;
        }
        if (!leader || !leader->IsAlive())
            return;

        // a player crossing the city on a mount, or sent to the army by Krennan
        if (leader->IsPlayer() && !me->IsWithinDistInMap(leader, 70.0f))
        {
            me->CombatStop(true);
            me->NearTeleportTo(leader->GetPositionX(), leader->GetPositionY(), leader->GetPositionZ(), leader->GetOrientation());
        }

        // whoever hits the player is called to order by one of his men
        for (Unit* attacker : *leader->getAttackers())
            if (attacker->IsCreature() && attacker->IsAlive() && attacker->getVictim() == leader && me->IsWithinDistInMap(attacker, 40.0f))
            {
                attacker->AddThreat(me, 1000.0f);
                if (me->getVictim() != attacker)
                    AttackStart(attacker);
                return;
            }

        Unit* victim = me->getVictim();
        if (victim && victim->IsAlive() && me->IsWithinDistInMap(leader, 40.0f))
        {
            if (victim->IsCreature())
                victim->AddThreat(me, 400.0f);
            return;
        }

        if (victim)
        {
            me->CombatStop(true);
            me->DeleteThreatList();
        }

        if (me->IsWithinDistInMap(leader, 35.0f))
        {
            Unit* enemy = leader->getVictim();
            if (!enemy || !enemy->IsAlive() || !me->IsValidAttackTarget(enemy))
                enemy = me->SelectNearestTarget(leader->isInCombat() ? 25.0f : 12.0f);
            // his men follow the player on a banshee, they do not choose it for him
            if (enemy && IsForThePlayers(enemy) && enemy != leader->getVictim())
                enemy = nullptr;
            if (enemy && enemy->IsAlive() && leader->IsWithinDistInMap(enemy, 30.0f))
            {
                AttackStart(enemy);
                return;
            }
        }

        me->SetHomePosition(leader->GetPosition());
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
        {
            me->SetWalk(false);
            me->GetMotionMaster()->MoveFollow(leader, _distance, _angle);
        }
    }

    ObjectGuid _leaderGuid;
    Position _objective;
    Position const* _rank = nullptr;
    uint32 _departMs = 0;
    uint32 _assaultMs = 0;
    float _angle = 0.0f;
    float _distance = 3.0f;
};

namespace GilneasBattle
{
    inline std::vector<Creature*> GetGuardians(Player* player)
    {
        std::vector<Creature*> guards;
        for (ObjectGuid const& guid : player->m_Controlled)
            if (Creature* guard = ObjectAccessor::GetCreature(*player, guid))
                if (guard->GetEntry() == NPC_GILNEAN_MILITIA_BATTLE && guard->IsAlive())
                    guards.push_back(guard);
        return guards;
    }

    // Four Gilnean Militia follow every player on the quest, wherever he is in the city: the missing ones come back at his side.
    inline void CallGuardians(Player* player)
    {
        if (!player->IsAlive() || !player->IsInWorld() || player->GetMapId() != 654 || !(player->GetPhaseMask() & PHASEMASK_BATTLE)
            || player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY) != QUEST_STATUS_INCOMPLETE)
            return;

        SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(SUMMON_PROPERTIES_GUARDIAN);
        for (size_t count = GetGuardians(player).size(); count < GUARDIANS_PER_PLAYER; ++count)
        {
            Position pos;
            float x, y, z;
            player->GetNearPoint(player, x, y, z, 0.0f, 3.0f, player->GetOrientation() + float(M_PI) + frand(-1.2f, 1.2f));
            pos.Relocate(x, y, z, player->GetOrientation());
            TempSummon* guard = player->SummonCreature(NPC_GILNEAN_MILITIA_BATTLE, pos, ObjectGuid::Empty, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000, 0, properties);
            if (!guard)
                return;
            guard->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SPELL_GUARDIAN_TITLE);
            guard->AI()->SetGUID(player->GetGUID(), GUID_BATTLE_LEADER);
        }
    }
}

// The guardians are lost when the player logs out: they are back at his side a few seconds after he returns.
class player_gilneas_battle_guardians : public PlayerScript
{
public:
    player_gilneas_battle_guardians() : PlayerScript("player_gilneas_battle_guardians") { }

    void OnLogin(Player* player) override
    {
        if (player->GetMapId() == 654 && player->GetQuestStatus(GilneasBattle::QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
            player->AddDelayedEvent(4000, [player]() -> void { GilneasBattle::CallGuardians(player); });
    }
};

// 71388 - Rapier of the Gilnean Patriots: rallies the guardians of the player and inspires them with him.
class spell_gilneas_rapier_of_the_patriots : public SpellScript
{
    PrepareSpellScript(spell_gilneas_rapier_of_the_patriots);

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        GilneasBattle::CallGuardians(player);
        for (Creature* guard : GilneasBattle::GetGuardians(player))
            player->AddAura(GetSpellInfo()->Id, guard);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_gilneas_rapier_of_the_patriots::HandleAfterCast);
    }
};

// Prince Liam Greymane 38218, before the gates of the city: runs the whole battle.
struct npc_prince_liam_greymane_gilneas : public ScriptedAI
{
    npc_prince_liam_greymane_gilneas(Creature* creature) : ScriptedAI(creature)
    {
        GilneasBattle::BattleLiamGuid = me->GetGUID();
        me->SetReactState(REACT_PASSIVE);
    }

    void JustRespawned() override
    {
        ScriptedAI::JustRespawned();
        _scheduler.CancelAll();
        _running = false;
        _marching = false;
        _finale = false;
        _emptyMs = 0;
        _gorerotMs = 0;
        _stormed = false;
        _fallenBanshees.clear();
        _army.clear();
        _actors.clear();
        me->SetVisible(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        using namespace GilneasBattle;

        if (action == ACTION_START_BATTLE && !_running)
            StartBattle();
        else if (action == ACTION_START_FINALE && _running && !_finale)
            StartFinale();
        else if (action >= ACTION_RESUME_AT_THE_BRIDGE && action <= ACTION_RESUME_AT_THE_COURT && !_running)
            Resume(action);
        else if (action == ACTION_RESET_BATTLE && _running)
            EndBattle();
    }

    uint32 GetData(uint32 type) const override
    {
        return type == GilneasBattle::DATA_BATTLE_RUNNING ? uint32(_running) : 0;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        // the prince does not fall before his time
        if (me->HealthBelowPctDamaged(30, damage))
            damage = 0;
    }

    void EnterEvadeMode() override
    {
        me->CombatStop(true);
        me->DeleteThreatList();
        if (_running && !_marching)
            me->GetMotionMaster()->MovePoint(0, me->GetHomePosition());
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!_running)
        {
            if (_scanMs <= diff)
            {
                _scanMs = 2000;
                std::list<Player*> players;
                me->GetPlayerListInGrid(players, 30.0f);
                for (Player* player : players)
                    if (player->IsAlive() && player->GetQuestStatus(GilneasBattle::QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
                    {
                        StartBattle();
                        break;
                    }
            }
            else
                _scanMs -= diff;
            return;
        }

        if (_marching)
        {
            if (me->movespline->Finalized())
            {
                _marching = false;
                me->Dismount();
                me->SetHomePosition(me->GetPosition());
                me->SetReactState(REACT_AGGRESSIVE);
            }
            return;
        }

        if (me->GetReactState() != REACT_AGGRESSIVE)
            return;

        if (_scanMs <= diff)
        {
            _scanMs = 1500;
            Position const& post = me->GetHomePosition();
            if (me->getVictim() && !me->IsWithinDist2d(post.GetPositionX(), post.GetPositionY(), 30.0f))
                EnterEvadeMode();
            else if (!me->getVictim())
                if (Unit* enemy = me->SelectNearestTarget(18.0f))
                    AttackStart(enemy);
        }
        else
            _scanMs -= diff;

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    template <size_t N>
    void March(G3D::Vector3 const (&path)[N])
    {
        me->CombatStop(true);
        me->DeleteThreatList();
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeed(MOVE_RUN, 1.14286f, true);
        GilneasBattle::MoveAlong(me, path);
        _marching = true;
    }

    // The characters of the story are spawned in the city: found once, and sent back to their place when the battle is over.
    Creature* Actor(uint32 entry)
    {
        auto itr = _actors.find(entry);
        if (itr != _actors.end())
            return ObjectAccessor::GetCreature(*me, itr->second);

        Creature* actor = me->FindNearestCreature(entry, 300.0f, true);
        if (actor)
            _actors[entry] = actor->GetGUID();
        return actor;
    }

    void ActorTalk(uint32 entry, uint8 group)
    {
        if (Creature* actor = Actor(entry))
            actor->AI()->Talk(group);
    }

    void At(uint32 ms, std::function<void()> action)
    {
        _scheduler.Schedule(std::chrono::milliseconds(ms), [action](TaskContext /*context*/) { action(); });
    }

    void StartBattle()
    {
        using namespace GilneasBattle;

        _running = true;
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);

        std::list<Creature*> soldiers;
        me->GetCreatureListWithEntryInGrid(soldiers, NPC_GILNEAN_MILITIA_BATTLE, 50.0f);
        soldiers.remove_if([](Creature* soldier) { return !soldier->IsAlive() || soldier->isSummon(); });
        soldiers.sort([this](Creature* a, Creature* b) { return me->GetExactDist2dSq(a) < me->GetExactDist2dSq(b); });
        for (Creature* soldier : soldiers)
            _army.push_back(soldier->GetGUID());

        // the first words come right after the quest is taken
        uint32 const speech[] = { 3000, 11100, 22500, 33800, 45100, 56500, 60700 };
        for (uint8 i = 0; i < uint8(std::size(speech)); ++i)
            At(speech[i], [this, i] { Talk(SAY_LIAM_SPEECH_FIRST + i); });
        At(60700, [this] { Charge(); });

        LookAfterPlayers();
    }

    void LookAfterPlayers()
    {
        _scheduler.Schedule(1s, [this](TaskContext context)
        {
            if (!me->HasAura(GilneasBattle::SPELL_SOLDIER_OF_GILNEAS))
                DoCast(me, GilneasBattle::SPELL_SOLDIER_OF_GILNEAS, true);
            if (UpdatePlayers())
                context.Repeat(5s);
            else
                EndBattle();
        });
    }

    // A player who comes back after a disconnection, or once the battle has been abandoned, finds it where he left it.
    void Resume(int32 action)
    {
        using namespace GilneasBattle;

        _running = true;
        me->setActive(true);
        me->Dismount();
        LookAfterPlayers();

        switch (action)
        {
            case ACTION_RESUME_AT_THE_BRIDGE:
                me->NearTeleportTo(-1559.54f, 1335.53f, 35.56f, 4.1f);
                PlaceCannons();
                At(1000, [this] { GoDownToTheBridge(); });
                break;
            case ACTION_RESUME_AT_THE_BARRICADE:
                me->NearTeleportTo(-1677.19f, 1307.97f, 19.90f, 3.1f);
                At(1000, [this] { WakeGorerot(); });
                break;
            case ACTION_RESUME_AT_THE_COURT:
                me->NearTeleportTo(-1719.91f, 1398.67f, 21.67f, 0.85f);
                AdvanceToCourt();
                break;
            default:
                break;
        }
    }

    void Charge()
    {
        using namespace GilneasBattle;

        // the first ranks ride with Liam, the last ones hold the gate, each pair in between has its own objective
        size_t const squads = std::size(SquadObjectives);
        for (size_t i = 0; i < _army.size(); ++i)
        {
            Creature* soldier = ObjectAccessor::GetCreature(*me, _army[i]);
            if (!soldier)
                continue;

            soldier->HandleEmoteCommand(EMOTE_ONESHOT_BATTLE_ROAR);
            if (i < ARMY_WITH_LIAM)
                soldier->AI()->SetGUID(me->GetGUID(), GUID_BATTLE_LEADER);
            else if (i + ARMY_AT_THE_GATE < _army.size())
            {
                size_t const squad = (i - ARMY_WITH_LIAM) / SQUAD_SIZE;
                Position objective = SquadObjectives[squad % squads];
                objective.Relocate(objective.GetPositionX() + frand(-1.5f, 1.5f), objective.GetPositionY() + frand(-1.5f, 1.5f), objective.GetPositionZ());
                if (npc_gilnean_militia_battle* militia = dynamic_cast<npc_gilnean_militia_battle*>(soldier->AI()))
                    militia->Assault(objective, 500 + uint32(squad) * 150);
            }
        }
        March(PathGates);

        PlaceCannons();
        At(18400, [this] { Talk(SAY_LIAM_PUSH_BACK); });
        WhenPlayersAreHere(62000, GilneasBattle::PathSquare[5], [this] { CrossTheSquare(); });
    }

    void CrossTheSquare()
    {
        March(GilneasBattle::PathSquare);
        WhenPlayersAreHere(35700, GilneasBattle::PathStairs[2], [this] { GoDownToTheBridge(); });
    }

    void GoDownToTheBridge()
    {
        using namespace GilneasBattle;

        March(PathStairs);
        At(1700, [this] { Talk(SAY_LIAM_PUSH_BACK); });
        At(1000, [this] { OpenFire(); });
        At(9800, [this] { Talk(SAY_LIAM_ABOMINATIONS); });
        At(19600, [this] { ActorTalk(NPC_LORNA_CROWLEY_BATTLE, SAY_LORNA_CANNONS); });
        WhenPlayersAreHere(30900, PathBridge[4], [this] { TakeTheBridge(); }, false);
    }

    void TakeTheBridge()
    {
        using namespace GilneasBattle;

        Talk(SAY_LIAM_LORNA);
        LureAbominations();
        March(PathBridge);
        At(17800, [this] { Talk(SAY_LIAM_CROWLEY_AHEAD); });
        At(72700, [this] { Talk(SAY_LIAM_ATTACK); });
        WhenPlayersAreHere(89300, PathBarricade[6], [this] { WakeGorerot(); });
    }

    void WakeGorerot()
    {
        using namespace GilneasBattle;

        ActorTalk(NPC_GOREROT, SAY_GOREROT_CRUSH);
        At(2700, [this]
        {
            if (Creature* gorerot = Actor(NPC_GOREROT))
                gorerot->AI()->DoAction(ACTION_GOREROT_LEAP);
        });
        // only for those who can see whom he is talking about
        _scheduler.Schedule(10s, [this](TaskContext context)
        {
            Creature* gorerot = Actor(NPC_GOREROT);
            if (!gorerot || !gorerot->IsAlive())
                return;
            if (HasPlayerNear(gorerot, 70.0f))
            {
                ActorTalk(NPC_DARIUS_CROWLEY_BATTLE, SAY_CROWLEY_CATAPULTS);
                context.Repeat(27s);
            }
            else
                context.Repeat(3s);
        });
        WhenPlayersAreHere(20000, PathBarricade[6], [this] { JoinTheBarricade(); });
    }

    void JoinTheBarricade()
    {
        March(GilneasBattle::PathBarricade);
        // the army moves on once Gorerot is down, or after four minutes of fight
        _scheduler.Schedule(5s, [this](TaskContext context)
        {
            Creature* gorerot = Actor(GilneasBattle::NPC_GOREROT);
            if (gorerot && gorerot->IsAlive())
            {
                if (HasPlayerNear(gorerot, 100.0f))
                    _gorerotMs += 1000;
                if (_gorerotMs < 240000)
                {
                    context.Repeat(1s);
                    return;
                }
                ActorTalk(GilneasBattle::NPC_DARIUS_CROWLEY_BATTLE, GilneasBattle::SAY_CROWLEY_JOIN_FATHER);
            }
            else if (_marching)
            {
                context.Repeat(1s);
                return;
            }
            AdvanceToCourt();
        });
    }

    bool HasPlayerNear(Creature* center, float range) const
    {
        std::list<Player*> players;
        center->GetPlayerListInGrid(players, range);
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(GilneasBattle::QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
                return true;
        return false;
    }

    // The army does not go on without the players: it waits for those left behind, and leaves whatever fight it is in to join
    // those who go ahead, or come close to the next place.
    void WhenPlayersAreHere(uint32 ms, G3D::Vector3 const& next, std::function<void()> action, bool canHurry = true)
    {
        uint32 const start = getMSTime();
        _scheduler.Schedule(std::chrono::milliseconds(std::min<uint32>(ms, 5000)), [this, ms, next, action, canHurry, start](TaskContext context)
        {
            bool const inTime = GetMSTimeDiffToNow(start) >= ms;
            if ((inTime && HasPlayerNear(me, 70.0f)) || ((inTime || canHurry) && !_marching && IsPlayerAhead(next)))
                action();
            else
                context.Repeat(1s);
        });
    }

    bool IsPlayerAhead(G3D::Vector3 const& next) const
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 500.0f);
        float const mine = me->GetExactDist2d(next.x, next.y);
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(GilneasBattle::QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE
                && player->GetExactDist2d(next.x, next.y) < std::max(mine - 25.0f, 40.0f))
                return true;
        return false;
    }

    void PlaceCannons()
    {
        using namespace GilneasBattle;

        for (Position const& pos : BridgeCannonPos)
            if (TempSummon* cannon = me->SummonCreature(NPC_EMBERSTONE_CANNON, pos, TEMPSUMMON_MANUAL_DESPAWN))
            {
                _cannons.push_back(cannon->GetGUID());
                // template faction 35 is friendly to all: its own shots, with no player inside, would hit no one
                cannon->setFaction(me->getFaction());
                float x, y, z;
                cannon->GetNearPoint(cannon, x, y, z, 0.0f, 2.0f, pos.GetOrientation() + float(M_PI) * 0.75f);
                if (TempSummon* villager = me->SummonCreature(NPC_FREED_EMBERSTONE_VILLAGER, x, y, z, pos.GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                    _cannons.push_back(villager->GetGUID());
            }
    }

    void OpenFire()
    {
        using namespace GilneasBattle;

        if (Creature* lorna = Actor(NPC_LORNA_CROWLEY_BATTLE))
            MoveAlong(lorna, PathLorna);

        _scheduler.Schedule(4s, [this](TaskContext context)
        {
            for (ObjectGuid const& guid : _cannons)
            {
                Creature* cannon = ObjectAccessor::GetCreature(*me, guid);
                if (!cannon || cannon->GetEntry() != NPC_EMBERSTONE_CANNON || (cannon->GetVehicleKit() && !cannon->GetVehicleKit()->HasEmptySeat(0)))
                    continue;   // a player fires this one
                if (Creature* abomination = cannon->FindNearestCreature(NPC_VILE_ABOMINATION, 70.0f))
                    cannon->CastSpell(abomination->GetPositionX(), abomination->GetPositionY(), abomination->GetPositionZ(), SPELL_EMBERSTONE_CANNON, true);
            }
            context.Repeat(4s, 6s);
        });
    }

    void LureAbominations()
    {
        using namespace GilneasBattle;

        std::list<Creature*> abominations;
        me->GetCreatureListWithEntryInGrid(abominations, NPC_VILE_ABOMINATION, 250.0f);
        for (Creature* abomination : abominations)
            for (Position const& pos : AbominationWavePos)
                if (abomination->IsAlive() && abomination->IsWithinDist2d(pos.GetPositionX(), pos.GetPositionY(), 8.0f))
                {
                    abomination->SetHomePosition(AbominationWaveDest);
                    if (!abomination->isInCombat())
                        abomination->GetMotionMaster()->MovePoint(0, AbominationWaveDest);
                    break;
                }
    }

    void AdvanceToCourt()
    {
        using namespace GilneasBattle;

        At(5000, [this] { March(PathCourt); });
        At(19800, [this] { Talk(SAY_LIAM_COMBAT); });
        At(35100, [this] { Talk(SAY_LIAM_COMBAT); });
        At(55200, [this] { Talk(SAY_LIAM_ATTACK); });
        _scheduler.Schedule(6s, [this](TaskContext context)
        {
            if (!WatchTheCourt())
                context.Repeat(1s);
        });
    }

    // Three banshees shield Sylvanas: nobody can touch her before they are gone. King Genn then comes to finish her. True once done.
    bool WatchTheCourt()
    {
        using namespace GilneasBattle;

        Creature* sylvanas = Actor(NPC_SYLVANAS_BATTLE);
        if (!sylvanas)
            return false;

        std::list<Creature*> banshees;
        sylvanas->GetCreatureListWithEntryInGrid(banshees, NPC_SOULTETHERED_BANSHEE, 60.0f);

        if (!_stormed)
        {
            if (!HasPlayerNear(sylvanas, 110.0f))
                return false;
            _stormed = true;
            StormTheCourt();
            return false;
        }

        size_t standing = 0;
        for (Creature* banshee : banshees)
        {
            if (!banshee->IsAlive())
                _fallenBanshees.insert(banshee->GetGUID());
            else if (!_fallenBanshees.count(banshee->GetGUID()))
                ++standing;
        }
        if (standing || !HasPlayerNear(sylvanas, 110.0f))
            return false;

        sylvanas->RemoveAurasDueToSpell(SPELL_BANSHEES_SHIELD);
        sylvanas->AI()->SetGUID(me->GetGUID(), GUID_BATTLE_LIAM);   // the players can go at her at once
        SpringTheTrap();
        return true;
    }

    // The men of King Genn come through the gate and take on the Forsaken of the court.
    void StormTheCourt()
    {
        using namespace GilneasBattle;

        Creature* genn = Actor(NPC_GENN_BATTLE);
        if (!genn)
            return;

        std::list<Creature*> soldiers;
        genn->GetCreatureListWithEntryInGrid(soldiers, NPC_GILNEAN_MILITIA_BATTLE, 50.0f);
        soldiers.remove_if([](Creature* soldier) { return !soldier->IsAlive() || soldier->isSummon() || soldier->AI()->GetData(DATA_FOLLOWS); });
        soldiers.sort([genn](Creature* a, Creature* b) { return genn->GetExactDist2dSq(a) < genn->GetExactDist2dSq(b); });

        size_t index = 0;
        for (Creature* soldier : soldiers)
        {
            _army.push_back(soldier->GetGUID());
            soldier->HandleEmoteCommand(EMOTE_ONESHOT_BATTLE_ROAR);
            if (npc_gilnean_militia_battle* militia = dynamic_cast<npc_gilnean_militia_battle*>(soldier->AI()))
                militia->StormTheCourt(CourtObjectives[index % std::size(CourtObjectives)], 500 + uint32(index) * 200, &CourtRanks[index % std::size(CourtRanks)]);
            ++index;
        }
    }

    void SpringTheTrap()
    {
        using namespace GilneasBattle;

        At(1, [this]
        {
            if (Creature* genn = Actor(NPC_GENN_BATTLE))
            {
                genn->AI()->Talk(SAY_GENN_BLOCK_RETREAT);
                genn->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                MoveAlong(genn, PathGenn);
            }
        });
        At(8000, [this]
        {
            if (Creature* genn = Actor(NPC_GENN_BATTLE))
            {
                genn->CastSpell(genn, SPELL_GREYMANE_TRANSFORM_FX, true);
                genn->GetMotionMaster()->MoveJump(GennFightPos, 20.0f, 12.0f);
                genn->AI()->Talk(SAY_GENN_SYLVANAS);
            }
        });
        At(10400, [this] { StartCourtFight(); });
        At(60000, [this]
        {
            if (!_finale)
                StartFinale();
        });
    }

    void StartCourtFight()
    {
        using namespace GilneasBattle;

        Creature* genn = Actor(NPC_GENN_BATTLE);
        Creature* sylvanas = Actor(NPC_SYLVANAS_BATTLE);
        if (!genn || !sylvanas)
            return;

        genn->SetHomePosition(GennFightPos);
        genn->SetReactState(REACT_AGGRESSIVE);
        genn->AI()->AttackStart(sylvanas);
        if (!sylvanas->getVictim())
            sylvanas->AI()->AttackStart(genn);
        sylvanas->AddThreat(genn, 100000.0f);   // the king holds her, whatever the players have already done to her
    }

    void StartFinale()
    {
        using namespace GilneasBattle;

        _finale = true;

        Creature* sylvanas = Actor(NPC_SYLVANAS_BATTLE);
        if (!sylvanas)
        {
            EndBattle();
            return;
        }

        sylvanas->AI()->DoAction(ACTION_START_FINALE);  // "Enough!", Banshee Queen's Wail
        if (sylvanas->GetExactDist2d(sylvanas->GetHomePosition().GetPositionX(), sylvanas->GetHomePosition().GetPositionY()) > 2.0f)
            sylvanas->NearTeleportTo(sylvanas->GetHomePosition());
        ClearCourt(sylvanas);
        if (Creature* genn = Actor(NPC_GENN_BATTLE))
        {
            genn->CombatStop(true);
            genn->SetReactState(REACT_PASSIVE);
            genn->GetMotionMaster()->MoveJump(GennKnockbackPos, 12.0f, 7.0f);
        }

        // the prince of the march gives way to the one of the scene, who comes out of the crowd on the other side
        me->CombatStop(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetVisible(false);

        At(2200, [this]
        {
            if (Creature* liam = Actor(NPC_PRINCE_LIAM_DYING))
            {
                liam->SetVisible(true);
                liam->SetWalk(false);
                liam->GetMotionMaster()->MovePoint(0, DyingLiamRunPos);
            }
        });
        At(3200, [this]
        {
            Creature* sylvanas = Actor(NPC_SYLVANAS_BATTLE);
            Creature* genn = Actor(NPC_GENN_BATTLE);
            if (!sylvanas || !genn)
                return;
            sylvanas->SetFacingToObject(genn);
            sylvanas->AI()->Talk(SAY_SYLVANAS_STUBBORN);
            sylvanas->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_READY_BOW);
        });
        At(6800, [this]
        {
            if (Creature* liam = Actor(NPC_PRINCE_LIAM_DYING))
            {
                liam->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                liam->AI()->Talk(SAY_DYING_LIAM_FATHER);
                MoveAlong(liam, PathDyingLiam);
            }
        });
        At(12800, [this]
        {
            if (Creature* sylvanas = Actor(NPC_SYLVANAS_BATTLE))
            {
                sylvanas->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_ONESHOT_NONE);
                if (Creature* liam = Actor(NPC_PRINCE_LIAM_DYING))
                    sylvanas->SetFacingToObject(liam);
                if (Creature* liam = Actor(NPC_PRINCE_LIAM_DYING))
                    sylvanas->CastSpell(liam, SPELL_SHOOT_ARROW, true);

                std::list<Player*> players;
                sylvanas->GetPlayerListInGrid(players, 100.0f);
                for (Player* player : players)
                    if (player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
                        player->KilledMonsterCredit(NPC_BATTLE_CREDIT);
            }
        });
        At(13200, [this]
        {
            ActorTalk(NPC_GENN_BATTLE, SAY_GENN_LIAM_NO);
            if (Creature* liam = Actor(NPC_PRINCE_LIAM_DYING))
                liam->SetStandState(UNIT_STAND_STATE_DEAD);
            if (Creature* genn = Actor(NPC_GENN_BATTLE))
            {
                genn->RemoveAurasDueToSpell(SPELL_GREYMANE_TRANSFORM_FX);
                genn->SetWalk(true);
                genn->GetMotionMaster()->MovePoint(0, GennGriefPos);
            }
        });
        At(14500, [this] { ActorTalk(NPC_SYLVANAS_BATTLE, SAY_SYLVANAS_WASTE); });
        At(17500, [this]
        {
            if (Creature* sylvanas = Actor(NPC_SYLVANAS_BATTLE))
            {
                MoveAlong(sylvanas, PathSylvanasFlees);
                sylvanas->DespawnOrUnsummon(9000);
            }
            if (Creature* genn = Actor(NPC_GENN_BATTLE))
                genn->CastSpell(genn, SPELL_KNEEL, true);
        });
        At(19800, [this] { ActorTalk(NPC_PRINCE_LIAM_DYING, SAY_DYING_LIAM_WE_DID_IT); });
        At(24000, [this] { ActorTalk(NPC_PRINCE_LIAM_DYING, SAY_DYING_LIAM_TOOK_BACK); });
        At(45000, [this] { EndBattle(); });
    }

    void ClearCourt(Creature* sylvanas)
    {
        using namespace GilneasBattle;

        for (uint32 entry : { uint32(NPC_FORSAKEN_CROSSBOWMAN), uint32(NPC_FORSAKEN_INFANTRY), uint32(NPC_SOULTETHERED_BANSHEE) })
        {
            std::list<Creature*> forsaken;
            sylvanas->GetCreatureListWithEntryInGrid(forsaken, entry, 50.0f);
            for (Creature* creature : forsaken)
                creature->DespawnOrUnsummon();
        }
    }

    // False once nobody is left for five minutes.
    bool UpdatePlayers()
    {
        using namespace GilneasBattle;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 500.0f);
        bool anyone = false;
        for (Player* player : players)
        {
            QuestStatus const status = player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY);
            anyone |= status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
            CallGuardians(player);
        }

        _emptyMs = anyone ? 0 : _emptyMs + 5000;
        return _emptyMs < 300000;
    }

    // Everybody goes back to his place: the spawns return on their own respawn timer, ready for the next assault.
    void EndBattle()
    {
        using namespace GilneasBattle;

        _scheduler.CancelAll();
        _running = false;

        for (ObjectGuid const& guid : _cannons)
            if (Creature* cannon = ObjectAccessor::GetCreature(*me, guid))
                cannon->DespawnOrUnsummon();
        _cannons.clear();
        for (ObjectGuid const& guid : _army)
            if (Creature* soldier = ObjectAccessor::GetCreature(*me, guid))
                soldier->DespawnOrUnsummon();
        for (auto const& actor : _actors)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, actor.second))
                creature->DespawnOrUnsummon();

        // the fallen Forsaken come back for the next assault
        for (uint32 entry : { uint32(NPC_FORSAKEN_INFANTRY), uint32(NPC_FORSAKEN_CROSSBOWMAN), uint32(NPC_VILE_ABOMINATION), uint32(NPC_SOULTETHERED_BANSHEE) })
        {
            std::list<Creature*> fallen;
            me->GetCreatureListWithEntryInGrid(fallen, entry, 700.0f);
            for (Creature* creature : fallen)
                if (!creature->IsAlive())
                    creature->SetRespawnTime(60);
        }

        me->setActive(false);
        me->DespawnOrUnsummon(1000);
    }

    TaskScheduler _scheduler;
    GuidVector _army;
    GuidVector _cannons;
    std::map<uint32, ObjectGuid> _actors;
    uint32 _scanMs = 0;
    uint32 _emptyMs = 0;
    uint32 _gorerotMs = 0;
    std::set<ObjectGuid> _fallenBanshees;
    bool _stormed = false;
    bool _running = false;
    bool _marching = false;
    bool _finale = false;
};

// 72009 - Emberstone Cannon Effect: a player at the controls blows the abominations away, the villagers only wear them down.
class spell_gilneas_emberstone_cannon : public SpellScript
{
    PrepareSpellScript(spell_gilneas_emberstone_cannon);

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Creature* target = GetHitCreature();
        Unit* caster = GetCaster();
        if (!target || !caster)
            return;

        bool const manned = caster->IsPlayer() || (caster->GetVehicleKit() && caster->GetVehicleKit()->GetPassenger(0));
        SetHitDamage(std::max<int32>(GetHitDamage(), target->CountPctFromMaxHealth(manned ? 95 : 35)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_gilneas_emberstone_cannon::HandleHit, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Soultethered Banshee 38473: the three of them channel their shield on Lady Sylvanas and do nothing else until they are killed.
struct npc_gilneas_soultethered_banshee : public ScriptedAI
{
    npc_gilneas_soultethered_banshee(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (GilneasBattle::IsSparringPartner(attacker) && me->HealthBelowPctDamaged(80, damage))
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        GilneasBattle::StayDown(me);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_channelMs > diff)
        {
            _channelMs -= diff;
            return;
        }

        _channelMs = 2000;
        if (me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            return;
        if (Creature* sylvanas = me->FindNearestCreature(GilneasBattle::NPC_SYLVANAS_BATTLE, 60.0f))
            if (sylvanas->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
                DoCast(sylvanas, GilneasBattle::SPELL_BANSHEES_SHIELD);
    }

private:
    uint32 _channelMs = 1000;
};

// Prince Liam Greymane 38474, out of sight until he throws himself before the arrow.
struct npc_prince_liam_greymane_dying : public ScriptedAI
{
    npc_prince_liam_greymane_dying(Creature* creature) : ScriptedAI(creature) { Hide(); }

    void JustRespawned() override { Hide(); }
    void AttackStart(Unit* /*who*/) override { }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        damage = 0;     // the arrow is a scene, he still has his last words to say
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    void Hide()
    {
        me->SetVisible(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }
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

// Gorerot 38331: out of reach on the roof of the jail until he leaps down on the worgen, then smashes them until the catapults
// bring him down.
struct npc_gorerot : public ScriptedAI
{
    npc_gorerot(Creature* creature) : ScriptedAI(creature) { Perch(); }

    void JustRespawned() override
    {
        Perch();
        ScriptedAI::JustRespawned();
    }

    void Reset() override
    {
        _scheduler.CancelAll();
    }

    void DoAction(int32 action) override
    {
        if (action != GilneasBattle::ACTION_GOREROT_LEAP || _down)
            return;

        _down = true;
        me->SetHomePosition(GilneasBattle::GorerotGroundPos);
        me->GetMotionMaster()->MoveJump(GilneasBattle::GorerotGroundPos, 20.0f, 15.0f, GilneasBattle::POINT_GOREROT_LANDED);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != GilneasBattle::POINT_GOREROT_LANDED)
            return;

        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Unit* enemy = me->SelectNearestTarget(40.0f))
            AttackStart(enemy);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        if (GilneasBattle::IsSparringPartner(attacker) && me->HealthBelowPctDamaged(80, damage))
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        using namespace GilneasBattle;

        if (Creature* darius = me->FindNearestCreature(NPC_DARIUS_CROWLEY_BATTLE, 150.0f))
            darius->AI()->Talk(SAY_CROWLEY_JOIN_FATHER);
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
    void Perch()
    {
        _down = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    TaskScheduler _scheduler;
    bool _down = false;
};

// King Genn Greymane 38470, Lord Darius Crowley 38415, Lorna Crowley 38426 in the battle. Without a script they got
// the core's default AI, which plays the sniffed creature_text groups on their MinTimer in combat: Genn yelled
// "SYLVANAS!!" and "LIAM!! NO!!!" in a loop while the army was still at the jail, Darius repeated "He's too strong!"
// (EN/DE). Their lines come from Liam's script; this AI only fights.
struct npc_gilneas_battle_no_autotalk : public ScriptedAI
{
    npc_gilneas_battle_no_autotalk(Creature* creature) : ScriptedAI(creature) { TakePost(); }

    void JustRespawned() override
    {
        TakePost();
        ScriptedAI::JustRespawned();
    }

    // King Genn is far above everybody here: left to himself he would clear the court alone, before the army is there.
    // Each at his own place in the city, they call Liam when a player on the quest is there and no battle is on.
    void UpdateAI(uint32 diff) override
    {
        _checkMs += diff;
        if (_checkMs >= 5000)
        {
            _checkMs = 0;
            CallLiam();
        }

        ScriptedAI::UpdateAI(diff);
    }

    void CallLiam()
    {
        using namespace GilneasBattle;

        float range = 70.0f;
        int32 action = ACTION_RESUME_AT_THE_BRIDGE;
        if (me->GetEntry() == NPC_DARIUS_CROWLEY_BATTLE)
        {
            range = 90.0f;
            action = ACTION_RESUME_AT_THE_BARRICADE;
        }
        else if (me->GetEntry() == NPC_GENN_BATTLE)
        {
            range = 150.0f;
            action = ACTION_RESUME_AT_THE_COURT;
        }

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, range);
        for (Player* player : players)
        {
            if (!player->IsAlive() || player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY) != QUEST_STATUS_INCOMPLETE)
                continue;

            me->GetMap()->LoadGrid(-1408.7f, 1260.0f);
            if (Creature* liam = GetBattleLiam(me))
                liam->AI()->DoAction(action);
            return;
        }
    }

    uint32 _checkMs = 0;

    void TakePost()
    {
        bool const waits = me->GetEntry() == GilneasBattle::NPC_GENN_BATTLE;
        me->SetReactState(waits ? REACT_PASSIVE : REACT_AGGRESSIVE);
        if (waits)
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        // they all have a part to play until the end
        if (me->HealthBelowPctDamaged(30, damage))
            damage = 0;
    }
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

// Quest 24902 "The Hunt For Sylvanas": Tobias Mistmantle 38507 comes to the player in the inn when he takes the quest from Lorna
// Crowley 38611, and leads him along the canal, up to the walkway of the cathedral, where they spy on Sylvanas. Route and rhythm
// are the retail ones (sniff published in ShatterCore, gilneas_chapter_4.cpp). He goes on only while his player keeps up; a player
// who lost him, or logged out, finds him again next to Lorna. The scene and the credit stay in the SmartAI of Sylvanas 38530,
// Warhowl 38533 and Crenshaw 38537, summoned at the end.
namespace HuntForSylvanas
{
    enum
    {
        QUEST_HUNT_FOR_SYLVANAS = 24902,
        NPC_TOBIAS_HUNT         = 38507,
        NPC_SYLVANAS_HUNT       = 38530,
        NPC_GENERAL_WARHOWL     = 38533,
        NPC_HIGH_EXECUTOR       = 38537,
        NPC_FORSAKEN_GENERAL    = 38617,

        SAY_TOBIAS_AT_ONCE      = 0,
        SAY_TOBIAS_FOLLOW       = 1,
        SAY_TOBIAS_NOT_SEEN     = 2,
        SAY_TOBIAS_HIDE         = 4,
        SAY_TOBIAS_HEARD        = 5,
        SAY_GENERAL_READY       = 0,

        // Lorna stands in the phase of the battle too: what she summons would get its soldiers on its back
        PHASE_HUNT              = 524288 | 2097152,

        POINT_ROUTE             = 100,
        ROUTE_GENERAL           = 8,    // where they overhear the Forsaken General
    };

    Position const TobiasStart = { -1656.60f, 1602.85f, 23.52f, 4.199f };
    Position const TobiasHides = { -1617.58f, 1531.64f, 26.23f, 1.571f };

    Position const Route[] =
    {
        { -1648.38f, 1619.91f, 20.49f, 0.0f }, { -1627.25f, 1612.77f, 21.70f, 0.0f }, { -1589.10f, 1606.64f, 21.60f, 0.0f },
        { -1578.49f, 1628.04f, 20.61f, 0.0f }, { -1557.69f, 1622.51f, 20.73f, 0.0f }, { -1541.38f, 1615.75f, 20.49f, 0.0f },
        { -1523.84f, 1608.76f, 20.49f, 0.0f }, { -1497.43f, 1579.61f, 20.49f, 0.0f }, { -1490.69f, 1576.04f, 20.49f, 0.0f },
        { -1525.43f, 1582.96f, 26.67f, 0.0f }, { -1546.72f, 1569.55f, 29.28f, 0.0f }, { -1561.21f, 1566.29f, 29.28f, 0.0f },
        { -1566.11f, 1552.46f, 29.28f, 0.0f }, { -1586.55f, 1530.87f, 29.28f, 0.0f }, { -1603.38f, 1532.59f, 29.30f, 0.0f },
        { -1609.75f, 1535.88f, 29.30f, 0.0f },
    };

    // Over the canal, down into the street, over a low wall: the player finds his own way and is waited for on the other side.
    inline bool IsLeap(size_t point)
    {
        return point == 2 || point == 3 || point == 5;
    }

    Position const SummonPos[] =
    {
        { -1574.55f, 1542.17f, 29.21f, 3.893f },    // Sylvanas
        { -1571.86f, 1539.48f, 29.21f, 3.98f },     // General Warhowl
        { -1569.67f, 1537.31f, 29.219f, 3.92f },    // High Executor Crenshaw
    };
}

struct npc_tobias_mistmantle_hunt : public ScriptedAI
{
    npc_tobias_mistmantle_hunt(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode() override { }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        using namespace HuntForSylvanas;

        _playerGuid = guid;
        _scheduler.Schedule(500ms, [this](TaskContext /*context*/) { Talk(SAY_TOBIAS_AT_ONCE, _playerGuid); });
        _scheduler.Schedule(4s, [this](TaskContext /*context*/) { Talk(SAY_TOBIAS_FOLLOW, _playerGuid); });
        _scheduler.Schedule(6s, [this](TaskContext /*context*/) { _leading = true; });
        _scheduler.Schedule(12s, [this](TaskContext /*context*/) { Talk(SAY_TOBIAS_NOT_SEEN, _playerGuid); });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        using namespace HuntForSylvanas;

        if ((type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE) || id != uint32(POINT_ROUTE) + _next)
            return;

        _moving = false;
        if (_next == ROUTE_GENERAL)
        {
            _leading = false;
            _scheduler.Schedule(2s, [this](TaskContext /*context*/)
            {
                if (Creature* general = me->FindNearestCreature(NPC_FORSAKEN_GENERAL, 60.0f))
                    general->AI()->Talk(SAY_GENERAL_READY);
            });
            _scheduler.Schedule(11s, [this](TaskContext /*context*/) { Talk(SAY_TOBIAS_HEARD, _playerGuid); });
            _scheduler.Schedule(15s, [this](TaskContext /*context*/) { _leading = true; });
        }

        if (++_next >= std::size(Route))
            _scheduler.Schedule(1ms, [this](TaskContext /*context*/) { Hide(); });
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace HuntForSylvanas;

        _scheduler.Update(diff);

        if (_checkMs > diff)
        {
            _checkMs -= diff;
            return;
        }

        _checkMs = 500;
        Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
        if (!_hidden && (!player || player->GetQuestStatus(QUEST_HUNT_FOR_SYLVANAS) != QUEST_STATUS_INCOMPLETE || !me->IsWithinDistInMap(player, 200.0f)))
        {
            // gone, or far away: he will be waiting next to Lorna
            me->DespawnOrUnsummon();
            return;
        }

        if (!_leading || _hidden || !player)
            return;

        if (!me->IsWithinDistInMap(player, 35.0f))
        {
            if (!_waiting && !_moving)
            {
                _waiting = true;
                me->SetFacingToObject(player);
            }
            return;
        }

        _waiting = false;
        if (!_moving && _next < std::size(Route))
        {
            _moving = true;
            me->SetWalk(false);
            if (IsLeap(_next))
                me->GetMotionMaster()->MoveJump(Route[_next], 22.0f, 12.0f, POINT_ROUTE + _next);
            else
                me->GetMotionMaster()->MovePoint(POINT_ROUTE + _next, Route[_next]);
        }
    }

private:
    // "Quick! Hide in the water!"
    void Hide()
    {
        using namespace HuntForSylvanas;

        _hidden = true;
        Talk(SAY_TOBIAS_HIDE, _playerGuid);
        me->GetMotionMaster()->MoveJump(TobiasHides, 10.0f, 10.0f);
        me->SummonCreature(NPC_SYLVANAS_HUNT, SummonPos[0], TEMPSUMMON_TIMED_DESPAWN, 120000);
        me->SummonCreature(NPC_GENERAL_WARHOWL, SummonPos[1], TEMPSUMMON_TIMED_DESPAWN, 120000);
        me->SummonCreature(NPC_HIGH_EXECUTOR, SummonPos[2], TEMPSUMMON_TIMED_DESPAWN, 120000);
        me->DespawnOrUnsummon(130000);
    }

    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
    size_t _next = 0;
    uint32 _checkMs = 500;
    bool _leading = false;
    bool _moving = false;
    bool _waiting = false;
    bool _hidden = false;
};

// Lorna Crowley 38611, in the inn of Greymane Court.
struct npc_lorna_crowley_inn : public ScriptedAI
{
    npc_lorna_crowley_inn(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == HuntForSylvanas::QUEST_HUNT_FOR_SYLVANAS)
            CallTobias(player);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkMs > diff)
            _checkMs -= diff;
        else
        {
            _checkMs = 4000;
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 25.0f);
            for (Player* player : players)
                if (player->IsAlive() && player->GetQuestStatus(HuntForSylvanas::QUEST_HUNT_FOR_SYLVANAS) == QUEST_STATUS_INCOMPLETE)
                    CallTobias(player);
        }

        ScriptedAI::UpdateAI(diff);
    }

private:
    void CallTobias(Player* player)
    {
        using namespace HuntForSylvanas;

        ObjectGuid& tobiasGuid = _guides[player->GetGUID()];
        if (ObjectAccessor::GetCreature(*me, tobiasGuid))
            return;

        if (TempSummon* tobias = me->SummonCreature(NPC_TOBIAS_HUNT, TobiasStart, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, player->GetGUID()))
        {
            tobias->SetPhaseMask(PHASE_HUNT, true);
            tobiasGuid = tobias->GetGUID();
            tobias->AI()->SetGUID(player->GetGUID(), 0);
        }
    }

    std::map<ObjectGuid, ObjectGuid> _guides;
    uint32 _checkMs = 4000;
};

// Lady Sylvanas Windrunner 38469 (static, Greymane Court): cannot be killed; at 25% (or on Liam's time cap) she
// wails and the finale runs - only while the battle Liam is near, otherwise she just stays above 25%.
struct npc_lady_sylvanas_gilneas : public ScriptedAI
{
    npc_lady_sylvanas_gilneas(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        // once her banshees are gone she stays open to attack until her respawn, even when everybody lets go of her
        if (!_liamGuid.IsEmpty())
            return;

        _finale = false;
        _requestFinale = false;
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void JustRespawned() override
    {
        _liamGuid.Clear();
        ScriptedAI::JustRespawned();
        Reset();
    }

    // She never leaves the middle of the court: the last scene is played around her, Liam falls right before her.
    void AttackStart(Unit* who) override
    {
        if (who && me->Attack(who, true))
            me->SetFacingToObject(who);
    }

    void EnterEvadeMode() override
    {
        if (_liamGuid.IsEmpty())
        {
            ScriptedAI::EnterEvadeMode();
            return;
        }

        me->CombatStop(true);
        me->DeleteThreatList();
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == GilneasBattle::GUID_BATTLE_LIAM)
        {
            _liamGuid = guid;
            // her banshees are gone; she fights from the saddle
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            // Template boss health (~843k) left level 10-13 players hitting her for the whole 2 min cap; retail is a
            // short scripted fight. 25% of this is reached in about half a minute.
            // Her respawn after the finale despawn restores the template health.
            if (me->GetMaxHealth() > 30000)
            {
                me->SetMaxHealth(30000);
                me->SetFullHealth();
            }
        }
    }

    // Level 88 against players of level 13: she wears them down until the king takes her on, she does not kill them in one blow.
    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
    {
        if (victim->GetEntry() != GilneasBattle::NPC_GENN_BATTLE)
            damage = std::min<uint32>(damage, victim->CountPctFromMaxHealth(8));
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*dmgType*/) override
    {
        using namespace GilneasBattle;

        if (_finale)
        {
            damage = 0;
            return;
        }

        // the king brings her down in about half a minute, the players make it shorter
        if (damage && attacker && attacker->GetEntry() == NPC_GENN_BATTLE)
            damage = me->CountPctFromMaxHealth(5);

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

    void UpdateAI(uint32 diff) override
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

        if (me->IsWithinMeleeRange(me->getVictim()))
        {
            DoMeleeAttackIfReady();
            return;
        }

        if (_shootMs > diff)
        {
            _shootMs -= diff;
            return;
        }

        _shootMs = 2500;
        me->SetFacingToObject(me->getVictim());
        DoCastVictim(GilneasBattle::SPELL_SHOOT_ARROW, true);
    }

private:
    ObjectGuid _liamGuid;
    uint32 _shootMs = 1000;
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

        Creature* GetLiam()
        {
            Creature* liam = ObjectAccessor::GetCreature(*me, _liamGuid);
            if (!liam)
                liam = GilneasBattle::GetBattleLiam(me);
            _liamGuid = liam ? liam->GetGUID() : ObjectGuid::Empty;
            return liam;
        }

        bool IsBattleRunning() const
        {
            Creature* liam = ObjectAccessor::GetCreature(*me, _liamGuid);
            return liam && liam->IsAlive() && liam->IsAIEnabled && liam->AI()->GetData(GilneasBattle::DATA_BATTLE_RUNNING);
        }

        uint32 GetData(uint32 type) const override
        {
            return type == GilneasBattle::DATA_BATTLE_RUNNING ? uint32(IsBattleRunning()) : 0;
        }

        ObjectGuid GetGUID(int32 id) override
        {
            return id == GilneasBattle::GUID_BATTLE_LIAM && IsBattleRunning() ? _liamGuid : ObjectGuid::Empty;
        }

        void DoAction(int32 action) override
        {
            using namespace GilneasBattle;

            if (action == ACTION_START_BATTLE || action == ACTION_RESET_BATTLE)
                if (Creature* liam = GetLiam())
                    liam->AI()->DoAction(action);
        }

        // Lorna Crowley 37783, when a player takes the quest from her
        void SetData(uint32 type, uint32 /*data*/) override
        {
            using namespace GilneasBattle;

            if (type != DATA_QUEST_TAKEN)
                return;

            GetLiam();
            if (!IsBattleRunning())
            {
                DoAction(ACTION_START_BATTLE);
                return;
            }

            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 60.0f);
            for (Player* player : players)
                if (player->GetQuestStatus(QUEST_THE_BATTLE_FOR_GILNEAS_CITY) == QUEST_STATUS_INCOMPLETE)
                {
                    Talk(SAY_KRENNAN_JOIN, player->GetGUID());
                    return;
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
    RegisterCreatureAI(npc_captured_riding_bat);
    RegisterCreatureAI(npc_forsaken_catapult_invasion);
    RegisterCreatureAI(npc_gilneas_tunnel_vermin);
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
    RegisterSpellScript(spell_gilneas_emberstone_cannon);
    RegisterSpellScript(spell_gilneas_rapier_of_the_patriots);
    new player_gilneas_battle_guardians();
    RegisterCreatureAI(npc_stout_mountain_horse);
    new npc_krennan_aranas_battle();
    RegisterCreatureAI(npc_prince_liam_greymane_gilneas);
    RegisterCreatureAI(npc_gilnean_militia_battle);
    RegisterCreatureAI(npc_gilneas_battle_fighter);
    RegisterCreatureAI(npc_gilneas_soultethered_banshee);
    RegisterCreatureAI(npc_prince_liam_greymane_dying);
    RegisterCreatureAI(npc_lady_sylvanas_gilneas);
    RegisterCreatureAI(npc_gilneas_battle_no_autotalk);
    RegisterCreatureAI(npc_tobias_mistmantle_hunt);
    RegisterCreatureAI(npc_lorna_crowley_inn);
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
