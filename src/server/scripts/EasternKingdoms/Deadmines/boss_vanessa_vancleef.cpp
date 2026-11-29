/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Vanessa VanCleef (heroic only).
 *
 * After "Captain" Cookie dies the instance drops A Note From Vanessa. Reading it calls Vanessa (49429), who poisons the
 * group with the Nightmare Elixir and throws it into Vanessa's Nightmare: the nightmare Vanessa (49671) walks the group
 * through four short nightmares (Glubtok, Helix, the Foe Reaper and Ripsnarl's family) back to the ship, where the real
 * encounter (49541) is summoned. A wipe in the nightmare gives the note back.
 */

#include "ScriptMgr.h"
#include "deadmines.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

enum VanessaSpells
{
    // Vanessa VanCleef
    SPELL_BACKSLASH                 = 92619,
    SPELL_DEFLECTION                = 92614,
    SPELL_DEADLY_BLADES             = 92622,
    SPELL_VENGEANCE_OF_VANCLEEF     = 95542,
    SPELL_POWDER_EXPLOSION          = 96283,
    SPELL_FIERY_BLAZE               = 93484,
    SPELL_CLICK_ME                  = 95527,
    SPELL_ROPE_BEAM                 = 43785,

    // Intro
    SPELL_SITTING                   = 89279,
    SPELL_NOXIOUS_CONCOCTION        = 92100,
    SPELL_BLACKOUT                  = 92120,

    // Nightmares
    SPELL_ICICLE                    = 92189,
    SPELL_ICICLE_FALL               = 92201,
    SPELL_ICICLE_VISUAL             = 62453,
    SPELL_SPIRIT_STRIKE             = 59304,
    SPELL_ADRENALINE                = 92604
};

enum VanessaEvents
{
    // Vanessa VanCleef
    EVENT_BACKSLASH                 = 1,
    EVENT_VENGEANCE,
    EVENT_DEFLECTION,
    EVENT_DEADLY_BLADES,
    EVENT_DISAPPEAR,
    EVENT_SUMMON_ROPES,
    EVENT_ROPES_READY,
    EVENT_FIERY_BOOM,
    EVENT_CLEAR_SHIP,
    EVENT_SUMMON_ENFORCER,
    EVENT_SUMMON_SHADOWGUARD,
    EVENT_SUMMON_BLOODWIZARD,
    EVENT_POWDER_EXPLOSION,

    // Intro
    EVENT_INTRO_1,
    EVENT_INTRO_2,
    EVENT_INTRO_3,
    EVENT_INTRO_4,
    EVENT_INTRO_5,
    EVENT_INTRO_6,
    EVENT_INTRO_7,
    EVENT_INTRO_8,
    EVENT_INTRO_9,
    EVENT_INTRO_10,

    // Vanessa's Trap Bunny
    EVENT_PULL_PLAYERS,

    // Nightmare Vanessa
    EVENT_GLUBTOK_1,
    EVENT_GLUBTOK_2,
    EVENT_GLUBTOK_3,
    EVENT_GLUBTOK_4,
    EVENT_GLUBTOK_5,
    EVENT_HELIX_1,
    EVENT_HELIX_2,
    EVENT_HELIX_3,
    EVENT_HELIX_4,
    EVENT_HELIX_5,
    EVENT_MECHANICAL_1,
    EVENT_MECHANICAL_2,
    EVENT_MECHANICAL_3,
    EVENT_MECHANICAL_4,
    EVENT_RIPSNARL_1,
    EVENT_RIPSNARL_2,
    EVENT_RIPSNARL_3,
    EVENT_RIPSNARL_4,
    EVENT_RIPSNARL_ERIK,
    EVENT_RIPSNARL_CALISSA,
    EVENT_NIGHTMARE_END,
    EVENT_CHECK_WIPE,

    // Nightmare bosses
    EVENT_BECOME_ATTACKABLE,
    EVENT_ICICLE,
    EVENT_SPIRIT_STRIKE,
    EVENT_SPIDERS,
    EVENT_ICICLE_FALL,
    EVENT_TURN,
    EVENT_HOLD_CALISSA,

    // Rope
    EVENT_ROPE_SWING
};

enum VanessaActions
{
    ACTION_NIGHTMARE_PASS           = 1,
    ACTION_WORGEN_KILLED,
    ACTION_START_ACHIEVEMENT_TIMER,
    ACTION_CHECK_ACHIEVEMENT
};

enum VanessaMisc
{
    ACHIEVEMENT_VIGOROUS_VANCLEEF_VINDICATOR    = 5371,

    POINT_JUMP_DECK                 = 1,
    POINT_CABIN_ROOF,
    POINT_ROPE_AWAY,
    POINT_ROPE_BACK,

    GOSSIP_ACTION_READ_NOTE         = GOSSIP_ACTION_INFO_DEF + 1,

    WORGEN_KILLS_ERIK               = 3,
    WORGEN_KILLS_CALISSA            = 6,
    WORGEN_KILLS_END                = 7,

    NPC_CALISSA_HARRINGTON          = 49536
};

Position const VanessaSpawnPos          = { -75.58507f, -819.9636f, 47.06727f, 6.178465f };
Position const VanessaNightmareSpawnPos = { -230.717f, -563.0139f, 51.31293f, 1.047198f };
Position const GlubtokNightmareSpawnPos = { -229.3403f, -560.3629f, 51.31293f, 5.742133f };
Position const VanessaBossSpawnPos      = { -79.44965f, -819.8351f, 39.89838f, 0.01745329f };
Position const VanessaDeckJumpPos       = { -65.585f, -820.742f, 41.022f, 0.0f };
Position const VanessaDeckReturnPos     = { -65.93f, -820.33f, 40.98f, 0.0f };
Position const VanessaCabinRoofPos      = { -52.31f, -820.18f, 51.91f, 0.0f };
Position const NightmarePullPos         = { -205.7569f, -579.0972f, 42.98623f, 2.3f };

Position const VanessaAddSpawnPos[] =
{
    { -74.61f, -822.91f, 40.22f, 6.24f },   // Defias Shadowguard
    { -74.98f, -816.88f, 40.18f, 6.24f },   // Defias Enforcer
    { -76.12f, -819.95f, 40.08f, 6.24f }    // Defias Blood Wizard
};

Position const RopeSpawnPos[] =
{
    { -64.01f, -839.84f, 41.22f, 0.0f },
    { -66.82f, -839.92f, 40.97f, 0.0f },
    { -69.75f, -839.87f, 40.71f, 0.0f },
    { -72.32f, -839.71f, 40.48f, 0.0f },
    { -75.76f, -839.33f, 40.18f, 0.0f }
};

Position const RopeAwayPos = { -77.97f, -877.09f, 49.44f, 0.0f };
Position const RopeBackPos = { -64.02f, -839.84f, 41.22f, 0.0f };

Position const ElectricSparkPos[] =
{
    { -101.4959f, -648.5552f, 8.121676f, 0.04567058f },
    { -120.96f,   -638.3806f, 13.38522f, 6.237791f   },
    { -135.365f,  -623.0541f, 15.48179f, 6.237976f   },
    { -120.1277f, -617.6179f, 15.28394f, 0.04498905f },
    { -136.7082f, -604.6687f, 16.56965f, 6.2384f     },
    { -130.45f,   -586.5038f, 19.61726f, 6.238641f   },
    { -142.9731f, -574.9221f, 20.18317f, 6.238891f   }
};

Position const GlubtokNightmareFirePos[] =
{
    { -178.2031f, -594.9965f, 40.6501f,  4.415683f },
    { -220.625f,  -577.9618f, 21.06016f, 2.513274f },
    { -205.3056f, -563.6285f, 21.06016f, 5.25344f  },
    { -214.8958f, -546.7136f, 19.3898f,  4.712389f }
};

Position const EmmeSpawnPos     = { -98.63194f, -721.6268f, 8.547067f, 1.53589f };
Position const ErikSpawnPos     = { 5.239583f, -763.0868f, 9.800426f, 2.007129f };
Position const CalissaSpawnPos  = { -83.86406f, -775.2837f, 28.37906f, 1.710423f };
Position const JamesSpawnPos    = { -83.16319f, -774.9636f, 26.90351f, 1.710423f };

Position const EnragedWorgenEmmePos[] =
{
    { -97.79166f, -717.8542f, 8.668088f, 4.520403f },
    { -94.40278f, -719.7274f, 8.598646f, 3.560472f },
    { -101.9167f, -718.7552f, 8.726379f, 5.51524f  }
};

Position const EnragedWorgenErikPos[] =
{
    { 3.137153f, -760.0313f, 9.725998f, 5.393067f },
    { 8.798013f, -762.2252f, 9.625132f, 3.379143f },
    { 4.232807f, -766.6125f, 9.804724f, 1.292649f }
};

Position const NightmareSkitterlingPos[] =
{
    { -185.03f, -579.83f, 20.63f, 3.19f },
    { -186.59f, -573.01f, 20.95f, 5.61f },
    { -176.38f, -565.76f, 19.30f, 5.03f }
};

Position const DarkwebDevourerPos = { -181.68f, -566.33f, 51.11f, 5.15f };

Position const HelixNightmareSpawnPos       = { -174.85f, -579.76f, 19.31f, 3.14f };
Position const FoeReaperNightmareSpawnPos   = { -101.4549f, -663.6493f, 7.505813f, 1.85f };

// Raid boss whisper to everyone in the instance; the nightmare Vanessa is invisible for most of the event
static void SendNightmareMessage(Creature* source, std::string_view text)
{
    for (MapReference const& ref : source->GetMap()->GetPlayers())
        if (Player* player = ref.GetSource())
            source->Whisper(text, LANG_UNIVERSAL, player, true);
}

static void CastOnPlayersInRange(Creature* caster, uint32 spellId, float range)
{
    std::list<Player*> players;
    caster->GetPlayerListInGrid(players, range);
    for (Player* player : players)
        caster->CastSpell(player, spellId, true);
}

static void NotifyNightmareVanessa(InstanceScript* instance, int32 action)
{
    if (!instance)
        return;

    if (Creature* vanessa = instance->GetCreature(DATA_VANESSA_NIGHTMARE_NPC))
        if (vanessa->IsAIEnabled())
            vanessa->AI()->DoAction(action);
}

static void FinishNightmareStage(Creature* boss)
{
    // The group drops back into the nightmare for its next stage
    std::list<Player*> players;
    boss->GetPlayerListInGrid(players, 150.0f);
    for (Player* player : players)
        player->AddAura(SPELL_NIGHTMARE_AURA, player);

    SendNightmareMessage(boss, "The nightmare shifts!");
    NotifyNightmareVanessa(boss->GetInstanceScript(), ACTION_NIGHTMARE_PASS);
}

// 49541 - Vanessa VanCleef
struct boss_vanessa_vancleef : public BossAI
{
    boss_vanessa_vancleef(Creature* creature) : BossAI(creature, BOSS_VANESSA_VANCLEEF), _below51(false), _below26(false),
        _below25(false), _killed(false) { }

    void Reset() override
    {
        _Reset();
        _below51 = false;
        _below26 = false;
        _below25 = false;
        _killed = false;
        me->SetVisible(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        if (Creature* controller = instance->GetCreature(DATA_VANESSA_ANCHOR_BUNNY))
            if (controller->IsAIEnabled())
                controller->AI()->DoAction(ACTION_CHECK_ACHIEVEMENT);

        events.ScheduleEvent(EVENT_DEADLY_BLADES, 12s);
        events.ScheduleEvent(EVENT_DEFLECTION, 10s);
        events.ScheduleEvent(EVENT_SUMMON_ENFORCER, 9s);
        events.ScheduleEvent(EVENT_BACKSLASH, 15s);

        me->GetMotionMaster()->MoveJump(VanessaDeckJumpPos, 10.0f, 5.0f, POINT_JUMP_DECK);
        me->SetReactState(REACT_AGGRESSIVE);
        me->Yell("I will not share my father's fate! Your tale ends here!", LANG_UNIVERSAL);

        DoZoneInCombat();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        SetFieryBlaze(false);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        SetFieryBlaze(false);
    }

    void JustSummoned(Creature* summon) override
    {
        // The ropes are friendly vehicles: track them, but do not put them in combat
        if (summon->GetEntry() != NPC_ROPE)
        {
            BossAI::JustSummoned(summon);
            return;
        }

        summons.Summon(summon);
        summon->SummonCreature(NPC_VANESSAS_ROPE_ANCHOR, summon->GetPositionX(), summon->GetPositionY(), summon->GetPositionZ() + 40.0f, 0.0f,
            TEMPSUMMON_TIMED_DESPAWN, 10s);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
        {
            // She does not die by the players' hands: she blows herself up with the last barrel of mining powder
            damage = me->GetHealth() - 1;
            if (!_killed)
            {
                _killed = true;
                events.Reset();
                events.ScheduleEvent(EVENT_POWDER_EXPLOSION, 5s);
                me->TextEmote("Vanessa pulls out a final barrel of mining powder and ignites it! RUN!", attacker, true);
                me->RemoveAllAuras();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                DoCastSelf(SPELL_ROOT_SELF, true);
            }
            return;
        }

        if (_killed)
            return;

        if (!_below25 && me->HealthBelowPctDamaged(25, damage))
        {
            _below25 = true;
            events.ScheduleEvent(EVENT_VENGEANCE, 4s);
        }

        if (!_below26 && me->HealthBelowPctDamaged(26, damage))
        {
            _below26 = true;
            _below51 = true;
            events.ScheduleEvent(EVENT_DISAPPEAR, 1s);
        }
        else if (!_below51 && me->HealthBelowPctDamaged(51, damage))
        {
            _below51 = true;
            events.ScheduleEvent(EVENT_DISAPPEAR, 1s);
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_DEFLECTION:
                if (HealthAbovePct(25))
                {
                    DoCastSelf(SPELL_DEFLECTION);
                    events.Repeat(50s);
                }
                break;
            case EVENT_SUMMON_ENFORCER:
                if (HealthAbovePct(50))
                {
                    me->SummonCreature(NPC_DEFIAS_ENFORCER, VanessaAddSpawnPos[1], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    events.ScheduleEvent(EVENT_SUMMON_SHADOWGUARD, 15s);
                }
                break;
            case EVENT_SUMMON_SHADOWGUARD:
                if (HealthAbovePct(50))
                {
                    me->SummonCreature(NPC_DEFIAS_SHADOWGUARD, VanessaAddSpawnPos[0], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    events.ScheduleEvent(EVENT_SUMMON_BLOODWIZARD, 15s);
                }
                break;
            case EVENT_SUMMON_BLOODWIZARD:
                if (HealthAbovePct(50))
                {
                    me->SummonCreature(NPC_DEFIAS_BLOODWIZARD, VanessaAddSpawnPos[2], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    events.ScheduleEvent(EVENT_SUMMON_ENFORCER, 15s);
                }
                break;
            case EVENT_DEADLY_BLADES:
                DoCastSelf(SPELL_DEADLY_BLADES);
                events.Repeat(35s);
                break;
            case EVENT_BACKSLASH:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    DoCast(target, SPELL_BACKSLASH);
                events.Repeat(17s);
                break;
            case EVENT_VENGEANCE:
                me->AddAura(SPELL_VENGEANCE_OF_VANCLEEF, me);
                break;
            case EVENT_DISAPPEAR:
                // Vanessa hides on the cabin roof and sets the ship on fire; the ropes are the only way out
                me->Yell("Fools! This entire ship is rigged with explosives! Enjoy your fiery deaths!", LANG_UNIVERSAL);
                me->RemoveAllAuras();
                me->InterruptNonMeleeSpells(false);
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->GetMotionMaster()->Clear();
                me->GetMotionMaster()->MovePoint(POINT_CABIN_ROOF, VanessaCabinRoofPos, false);
                me->SetVisible(false);
                summons.DespawnAll();
                events.DelayEvents(10s);
                events.ScheduleEvent(EVENT_SUMMON_ROPES, 2s);
                break;
            case EVENT_SUMMON_ROPES:
                for (Position const& pos : RopeSpawnPos)
                    me->SummonCreature(NPC_ROPE, pos, TEMPSUMMON_MANUAL_DESPAWN);
                events.ScheduleEvent(EVENT_ROPES_READY, 1s);
                break;
            case EVENT_ROPES_READY:
                SendNightmareMessage(me, "Vanessa has detonated charges on the ship! Get to the ropes at the side of the boat!");
                for (ObjectGuid const& guid : summons)
                    if (Creature* rope = ObjectAccessor::GetCreature(*me, guid))
                        if (rope->GetEntry() == NPC_ROPE && rope->IsAlive())
                            rope->AddAura(SPELL_CLICK_ME, rope);
                events.ScheduleEvent(EVENT_FIERY_BOOM, 3s);
                break;
            case EVENT_FIERY_BOOM:
                SetFieryBlaze(true);
                events.ScheduleEvent(EVENT_CLEAR_SHIP, 2500ms);
                break;
            case EVENT_CLEAR_SHIP:
                SetFieryBlaze(false);
                me->SetVisible(true);
                me->GetMotionMaster()->MoveJump(VanessaDeckReturnPos, 10.0f, 8.0f, POINT_JUMP_DECK);
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* victim = me->SelectVictim())
                    AttackStart(victim);
                break;
            case EVENT_POWDER_EXPLOSION:
                DoCastSelf(SPELL_POWDER_EXPLOSION, true);
                if (me->IsAlive())
                    me->KillSelf();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (!me->IsAlive())
                return;
        }
    }

private:
    void SetFieryBlaze(bool apply)
    {
        std::list<Creature*> bunnies;
        me->GetCreatureListWithEntryInGrid(bunnies, NPC_GENERAL_PURPOSE_BUNNY_L2, 150.0f);
        for (Creature* bunny : bunnies)
        {
            if (!bunny->IsAlive())
                continue;

            if (apply)
                bunny->CastSpell(bunny, SPELL_FIERY_BLAZE, true);
            else
                bunny->RemoveAurasDueToSpell(SPELL_FIERY_BLAZE);
        }
    }

    bool _below51;
    bool _below26;
    bool _below25;
    bool _killed;
};

// 49550 - Rope
struct npc_rope_away : public ScriptedAI
{
    npc_rope_away(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->SetDisableGravity(true);
        me->SetCanFly(true);
        _events.Reset();
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (apply && who->GetTypeId() == TYPEID_PLAYER)
            _events.ScheduleEvent(EVENT_ROPE_SWING, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_ROPE_AWAY:
                // Swing over the water, then back onto the deck once the fire is gone
                me->GetMotionMaster()->MovePoint(POINT_ROPE_BACK, RopeBackPos, false);
                break;
            case POINT_ROPE_BACK:
                if (Vehicle* vehicle = me->GetVehicleKit())
                    if (Unit* passenger = vehicle->GetPassenger(0))
                        passenger->ExitVehicle();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            if (eventId == EVENT_ROPE_SWING)
                me->GetMotionMaster()->MovePoint(POINT_ROPE_AWAY, RopeAwayPos, false);
    }

private:
    EventMap _events;
};

// 49552 - Vanessa's Rope Anchor
struct npc_rope_ship : public ScriptedAI
{
    npc_rope_ship(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Unit* rope = summoner->ToUnit())
            DoCast(rope, SPELL_ROPE_BEAM, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 49564 - A Note From Vanessa
struct npc_note : public ScriptedAI
{
    npc_note(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GossipOptionNpc::None, "Continue reading... <Note: This will alert Vanessa to your presence!>", GOSSIP_SENDER_MAIN,
            GOSSIP_ACTION_READ_NOTE);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 const action = GetGossipActionFor(player, gossipListId);
        CloseGossipMenuFor(player);

        if (action != GOSSIP_ACTION_READ_NOTE || !_instance || _instance->GetData(DATA_VANESSA_NIGHTMARE) != NOT_STARTED)
            return true;

        _instance->SetData(DATA_VANESSA_NIGHTMARE, IN_PROGRESS);
        me->SummonCreature(NPC_VANESSA_VAN_CLEEF_INTRO, VanessaSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
        me->TextEmote("A shadowy figure appears in the ship's cabin!", nullptr, true);
        me->DespawnOrUnsummon();
        return true;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

// 49429 - Vanessa VanCleef
struct npc_vanessa_intro : public ScriptedAI
{
    npc_vanessa_intro(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(true);
        if (!me->HasAura(SPELL_SITTING))
            me->AddAura(SPELL_SITTING, me);

        _events.Reset();
        _events.ScheduleEvent(EVENT_INTRO_1, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INTRO_1:
                    me->TextEmote("You hear a voice from above the cabin door.", nullptr, true);
                    me->RemoveAurasDueToSpell(SPELL_SITTING);
                    _events.ScheduleEvent(EVENT_INTRO_2, 2s);
                    break;
                case EVENT_INTRO_2:
                    me->GetMotionMaster()->MoveJump(VanessaDeckReturnPos, 10.0f, 8.0f);
                    me->Say("I've been waiting a long time for this, you know.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_INTRO_3, 6s);
                    break;
                case EVENT_INTRO_3:
                    me->GetMotionMaster()->MovePoint(0, -65.41f, -838.43f, 41.10f);
                    me->Say("Biding my time, building my forces, studying the minds of my enemies.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_INTRO_4, 8s);
                    break;
                case EVENT_INTRO_4:
                    me->Say("I was never very good at hand-to-hand combat, you know. Not like my father.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_INTRO_5, 4s);
                    break;
                case EVENT_INTRO_5:
                    me->Say("But I always excelled at poison.", LANG_UNIVERSAL);
                    me->SetFacingTo(1.57f);
                    _events.ScheduleEvent(EVENT_INTRO_6, 3s);
                    break;
                case EVENT_INTRO_6:
                    CastOnPlayersInRange(me, SPELL_NOXIOUS_CONCOCTION, 150.0f);
                    _events.ScheduleEvent(EVENT_INTRO_7, 2s);
                    break;
                case EVENT_INTRO_7:
                    me->Say("Especially venoms that affect the mind.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_INTRO_8, 4s);
                    break;
                case EVENT_INTRO_8:
                    if (Creature* controller = _instance ? _instance->GetCreature(DATA_VANESSA_ANCHOR_BUNNY) : nullptr)
                        if (controller->IsAIEnabled())
                            controller->AI()->DoAction(ACTION_START_ACHIEVEMENT_TIMER);

                    CastOnPlayersInRange(me, SPELL_NIGHTMARE_ELIXIR, 150.0f);
                    CastOnPlayersInRange(me, SPELL_BLACKOUT, 150.0f);
                    me->TextEmote("Vanessa injects you with the Nightmare Elixir!", nullptr, true);
                    _events.ScheduleEvent(EVENT_INTRO_9, 4100ms);
                    break;
                case EVENT_INTRO_9:
                    CastOnPlayersInRange(me, SPELL_BLACKOUT, 150.0f);
                    me->SummonCreature(NPC_VANESSAS_TRAP_BUNNY, VanessaDeckReturnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    _events.ScheduleEvent(EVENT_INTRO_10, 4s);
                    break;
                case EVENT_INTRO_10:
                    me->DespawnOrUnsummon(3s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 49454 - Vanessa's Trap Bunny
struct npc_magma_pull : public ScriptedAI
{
    npc_magma_pull(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_PULL_PLAYERS, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_PULL_PLAYERS)
                continue;

            // The elixir drags the whole group into the first nightmare, in the foundry
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 150.0f);
            for (Player* player : players)
            {
                player->AddAura(SPELL_NIGHTMARE_AURA, player);
                player->NearTeleportTo(NightmarePullPos);
            }

            SendNightmareMessage(me, "The Nightmare Elixir takes hold!");
            me->GetMap()->SummonCreature(NPC_VANESSA_VAN_CLEEF_NIGHTMARE, VanessaNightmareSpawnPos);
            me->DespawnOrUnsummon(3s);
        }
    }

private:
    EventMap _events;
};

// 49671 - Vanessa VanCleef
struct npc_vanessa_nightmare : public ScriptedAI
{
    npc_vanessa_nightmare(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature), _stage(0),
        _worgenKills(0), _finished(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _summons.DespawnAll();
        _stage = 0;
        _worgenKills = 0;
        _finished = false;

        me->Say("Poor Glubtok. When his powers manifested, his own ogre mound was the first to burn.", LANG_UNIVERSAL);
        me->SummonCreature(NPC_GLUBTOK_NIGHTMARE, GlubtokNightmareSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
        _events.ScheduleEvent(EVENT_GLUBTOK_1, 3500ms);
        _events.ScheduleEvent(EVENT_CHECK_WIPE, 5s);
    }

    void JustSummoned(Creature* summon) override
    {
        // The real encounter must survive the end of the nightmare
        if (summon->GetEntry() != NPC_VANESSA_VAN_CLEEF)
            _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_NIGHTMARE_PASS:
                _summons.DespawnAll();
                switch (++_stage)
                {
                    case 1:
                        _events.ScheduleEvent(EVENT_HELIX_1, 3500ms);
                        break;
                    case 2:
                        _events.ScheduleEvent(EVENT_MECHANICAL_1, 3500ms);
                        break;
                    case 3:
                        _events.ScheduleEvent(EVENT_RIPSNARL_1, 3500ms);
                        break;
                    default:
                        break;
                }
                break;
            case ACTION_WORGEN_KILLED:
                switch (++_worgenKills)
                {
                    case WORGEN_KILLS_ERIK:
                        _events.ScheduleEvent(EVENT_RIPSNARL_ERIK, 0s);
                        break;
                    case WORGEN_KILLS_CALISSA:
                        _events.ScheduleEvent(EVENT_RIPSNARL_CALISSA, 0s);
                        break;
                    case WORGEN_KILLS_END:
                        _events.ScheduleEvent(EVENT_NIGHTMARE_END, 0s);
                        break;
                    default:
                        break;
                }
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                // Glubtok's nightmare
                case EVENT_GLUBTOK_1:
                    for (Position const& pos : GlubtokNightmareFirePos)
                        if (Creature* fire = me->SummonCreature(NPC_GLUBTOK_NIGHTMARE_FIRE_BUNNY, pos, TEMPSUMMON_MANUAL_DESPAWN))
                            fire->SetUninteractible(true);
                    me->Say("Deep within his soul, the thing he feared most of all was... himself!", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_GLUBTOK_2, 3s);
                    break;
                case EVENT_GLUBTOK_2:
                    SendNightmareMessage(me, "You have entered Glubtok's Nightmare!");
                    _events.ScheduleEvent(EVENT_GLUBTOK_3, 4s);
                    break;
                case EVENT_GLUBTOK_3:
                    if (Creature* glubtok = me->FindNearestCreature(NPC_GLUBTOK_NIGHTMARE, 200.0f))
                        glubtok->GetMotionMaster()->MoveCharge(-174.85f, -579.76f, 19.31f, 10.0f);
                    SendNightmareMessage(me, "Get back to the ship!");
                    _events.ScheduleEvent(EVENT_GLUBTOK_4, 2s);
                    break;
                case EVENT_GLUBTOK_4:
                    me->SetVisible(false);
                    me->GetMotionMaster()->MovePoint(0, -178.85f, -585.76f, 19.31f);
                    break;
                // Helix's nightmare
                case EVENT_HELIX_1:
                    me->SetVisible(true);
                    me->Say("Most rogues prefer to cloak themselves in the shadows, but not Helix.", LANG_UNIVERSAL);
                    me->SummonCreature(NPC_HELIX_GEARBREAKER_NIGHTMARE, HelixNightmareSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    _events.ScheduleEvent(EVENT_HELIX_2, 3s);
                    break;
                case EVENT_HELIX_2:
                    me->Say("You never know what skitters in the darkness.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_HELIX_3, 10s);
                    break;
                case EVENT_HELIX_3:
                    SendNightmareMessage(me, "You have entered Helix's Nightmare!");
                    _events.ScheduleEvent(EVENT_HELIX_4, 1s);
                    break;
                case EVENT_HELIX_4:
                    SendNightmareMessage(me, "Nightmare spiders appear in the darkness! Kill Helix before his nightmare overwhelms you!");
                    me->SetVisible(false);
                    _events.ScheduleEvent(EVENT_HELIX_5, 2s);
                    break;
                case EVENT_HELIX_5:
                    me->GetMotionMaster()->MovePoint(0, -150.96f, -579.99f, 19.31f);
                    break;
                // The mechanical nightmare
                case EVENT_MECHANICAL_1:
                    for (Position const& pos : ElectricSparkPos)
                        if (Creature* spark = me->SummonCreature(NPC_VANESSA_LIGHTNING_PLATTER, pos, TEMPSUMMON_MANUAL_DESPAWN))
                            spark->SetUninteractible(true);
                    me->SetVisible(true);
                    if (_instance)
                        _instance->SetData(DATA_NIGHTMARE_HELIX, DONE);
                    me->Say("Can you imagine the life of a machine?", LANG_UNIVERSAL);
                    me->SummonCreature(NPC_FOE_REAPER_5000_NIGHTMARE, FoeReaperNightmareSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    _events.ScheduleEvent(EVENT_MECHANICAL_2, 4s);
                    break;
                case EVENT_MECHANICAL_2:
                    me->Say("A simple spark can mean the difference between life... and death.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_MECHANICAL_3, 3s);
                    break;
                case EVENT_MECHANICAL_3:
                    SendNightmareMessage(me, "You have entered the mechanical nightmare!");
                    _events.ScheduleEvent(EVENT_MECHANICAL_4, 3s);
                    break;
                case EVENT_MECHANICAL_4:
                    me->SetVisible(false);
                    me->GetMotionMaster()->MovePoint(0, -96.46f, -660.42f, 7.41f);
                    break;
                // Ripsnarl's nightmare
                case EVENT_RIPSNARL_1:
                    me->SetVisible(true);
                    me->Say("Ripsnarl wasn't always a bloodthirsty savage. Once, he even had a family.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_RIPSNARL_2, 4s);
                    break;
                case EVENT_RIPSNARL_2:
                    me->Say("He was called James Harrington. A tragedy in three parts.", LANG_UNIVERSAL);
                    _events.ScheduleEvent(EVENT_RIPSNARL_3, 6s);
                    break;
                case EVENT_RIPSNARL_3:
                    SendNightmareMessage(me, "You have entered Ripsnarl's Nightmare!");
                    if (_instance)
                        _instance->SetData(DATA_NIGHTMARE_MECHANICAL, DONE);
                    _events.ScheduleEvent(EVENT_RIPSNARL_4, 2s);
                    break;
                case EVENT_RIPSNARL_4:
                    CastOnPlayersInRange(me, SPELL_ADRENALINE, 150.0f);
                    me->SummonCreature(NPC_EMME_HARRINGTON, EmmeSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    SendNightmareMessage(me, "Save Emme Harrington!");
                    for (Position const& pos : EnragedWorgenEmmePos)
                        me->SummonCreature(NPC_ENRAGED_WORGEN, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    me->SetVisible(false);
                    me->GetMotionMaster()->MovePoint(0, -103.72f, -724.06f, 8.47f);
                    break;
                case EVENT_RIPSNARL_ERIK:
                    CastOnPlayersInRange(me, SPELL_ADRENALINE, 150.0f);
                    SendNightmareMessage(me, "Save Erik Harrington!");
                    me->SummonCreature(NPC_ERIK_HARRINGTON, ErikSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    for (Position const& pos : EnragedWorgenErikPos)
                        me->SummonCreature(NPC_ENRAGED_WORGEN, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    me->GetMotionMaster()->MovePoint(0, 2.56f, -776.13f, 9.52f);
                    break;
                case EVENT_RIPSNARL_CALISSA:
                {
                    CastOnPlayersInRange(me, SPELL_ADRENALINE, 150.0f);
                    SendNightmareMessage(me, "Save Calissa Harrington!");
                    me->GetMotionMaster()->MovePoint(0, JamesSpawnPos);
                    Creature* james = me->SummonCreature(NPC_JAMES_HARRINGTON, JamesSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    Creature* calissa = me->SummonCreature(NPC_CALISSA_HARRINGTON, CalissaSpawnPos, TEMPSUMMON_MANUAL_DESPAWN);
                    if (james && calissa && james->GetVehicleKit())
                        calissa->EnterVehicle(james, 0);
                    break;
                }
                case EVENT_NIGHTMARE_END:
                {
                    _finished = true;
                    for (MapReference const& ref : me->GetMap()->GetPlayers())
                    {
                        if (Player* player = ref.GetSource())
                        {
                            player->RemoveAurasDueToSpell(SPELL_NIGHTMARE_ELIXIR);
                            player->RemoveAurasDueToSpell(SPELL_NIGHTMARE_AURA);
                        }
                    }
                    SendNightmareMessage(me, "The Nightmare Elixir wears off!");
                    me->SummonCreature(NPC_VANESSA_VAN_CLEEF, VanessaBossSpawnPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 2min);
                    if (_instance)
                    {
                        _instance->SetData(DATA_VANESSA_NIGHTMARE, DONE);
                        if (Creature* note = _instance->GetCreature(DATA_VANESSA_NOTE))
                            note->DespawnOrUnsummon(3s);
                    }
                    _summons.DespawnAll();
                    me->DespawnOrUnsummon(5s);
                    break;
                }
                case EVENT_CHECK_WIPE:
                    if (_finished)
                        break;
                    if (!HasAlivePlayer())
                    {
                        // Wipe in the nightmare: the note comes back so the group can try again
                        _summons.DespawnAll();
                        if (_instance)
                            _instance->SetData(DATA_VANESSA_NIGHTMARE, FAIL);
                        me->DespawnOrUnsummon();
                        return;
                    }
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    bool HasAlivePlayer() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster())
                    return true;
        return false;
    }

    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;
    uint8 _stage;
    uint8 _worgenKills;
    bool _finished;
};

// 49481 - Collapsing Icicle
struct npc_icycle_dm : public ScriptedAI
{
    npc_icycle_dm(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_PACIFIED);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_ICICLE_FALL, 2500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_ICICLE_FALL)
            {
                DoCastSelf(SPELL_ICICLE_FALL);
                DoCastSelf(SPELL_ICICLE_VISUAL);
            }
        }
    }

private:
    EventMap _events;
};

// Shared part of the three nightmare bosses: they become attackable a little after appearing
struct npc_vanessa_nightmare_boss : public ScriptedAI
{
    npc_vanessa_nightmare_boss(Creature* creature, Milliseconds attackableDelay) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _attackableDelay(attackableDelay) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_BECOME_ATTACKABLE, _attackableDelay);
    }

    void JustDied(Unit* /*killer*/) override
    {
        FinishNightmareStage(me);
    }

protected:
    void BecomeAttackable()
    {
        me->SetVisible(true);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(false);
        me->SetImmuneToNPC(false);
    }

    InstanceScript* _instance;
    EventMap _events;
    Milliseconds _attackableDelay;
};

// 49670 - Glubtok
struct npc_glubtok_dm : public npc_vanessa_nightmare_boss
{
    npc_glubtok_dm(Creature* creature) : npc_vanessa_nightmare_boss(creature, 10s) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ICICLE, 6s, 8s);
        _events.ScheduleEvent(EVENT_SPIRIT_STRIKE, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BECOME_ATTACKABLE:
                    BecomeAttackable();
                    break;
                case EVENT_ICICLE:
                    if (!me->IsEngaged())
                        break;
                    if (Player* player = me->SelectNearestPlayer(200.0f))
                        DoCast(player, SPELL_ICICLE);
                    _events.Repeat(6s, 8s);
                    break;
                case EVENT_SPIRIT_STRIKE:
                    if (!me->IsEngaged())
                        break;
                    DoCastVictim(SPELL_SPIRIT_STRIKE);
                    _events.Repeat(5s, 7s);
                    break;
                default:
                    break;
            }
        }

        UpdateVictim();
    }
};

// 49674 - Helix Gearbreaker
struct npc_helix_dm : public npc_vanessa_nightmare_boss
{
    npc_helix_dm(Creature* creature) : npc_vanessa_nightmare_boss(creature, 15s), _summons(creature) { }

    void Reset() override
    {
        npc_vanessa_nightmare_boss::Reset();
        _summons.DespawnAll();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPIRIT_STRIKE, 6s);
        _events.ScheduleEvent(EVENT_SPIDERS, 2s);
        me->SummonCreature(NPC_DARKWEB_DEVOURER, DarkwebDevourerPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (Unit* victim = me->GetVictim())
            summon->AI()->AttackStart(victim);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustDied(Unit* killer) override
    {
        _summons.DespawnAll();
        npc_vanessa_nightmare_boss::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BECOME_ATTACKABLE:
                    BecomeAttackable();
                    break;
                case EVENT_SPIRIT_STRIKE:
                    if (!me->IsEngaged())
                        break;
                    DoCastVictim(SPELL_SPIRIT_STRIKE);
                    _events.Repeat(5s, 7s);
                    break;
                case EVENT_SPIDERS:
                    if (!me->IsEngaged())
                        break;
                    for (Position const& pos : NightmareSkitterlingPos)
                        me->SummonCreature(NPC_NIGHTMARE_SKITTERLING, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    _events.Repeat(3s, 4s);
                    break;
                default:
                    break;
            }
        }

        UpdateVictim();
    }

private:
    SummonList _summons;
};

// 49681 - Foe Reaper 5000
struct npc_mechanical_dm : public npc_vanessa_nightmare_boss
{
    npc_mechanical_dm(Creature* creature) : npc_vanessa_nightmare_boss(creature, 0s) { }

    void Reset() override
    {
        _events.Reset();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // Switched off until someone walks up to it
        if (me->IsEngaged() || who->GetTypeId() != TYPEID_PLAYER || !me->IsWithinDistInMap(who, 10.0f) || !me->IsWithinLOSInMap(who))
            return;

        BecomeAttackable();
        me->RemoveAurasDueToSpell(SPELL_OFF_LINE);
        AttackStart(who);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_SPIRIT_STRIKE, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_SPIRIT_STRIKE)
            {
                DoCastVictim(SPELL_SPIRIT_STRIKE);
                _events.Repeat(5s, 7s);
            }
        }
    }
};

// 49532 - Enraged Worgen
struct npc_enraged_worgen_dm : public ScriptedAI
{
    npc_enraged_worgen_dm(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoZoneInCombat();
    }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyNightmareVanessa(_instance, ACTION_WORGEN_KILLED);
    }

private:
    InstanceScript* _instance;
};

// 49539 - James Harrington
struct npc_james_dm : public ScriptedAI
{
    npc_james_dm(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_HOLD_CALISSA, 500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        NotifyNightmareVanessa(_instance, ACTION_WORGEN_KILLED);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_HOLD_CALISSA)
                continue;

            // James holds his daughter Calissa; the group has to kill him to save her
            Vehicle* vehicle = me->GetVehicleKit();
            if (!vehicle || !vehicle->GetPassenger(0))
            {
                _events.Repeat(500ms);
                continue;
            }

            DoZoneInCombat();
        }

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 49520 - Vanessa Lightning Platter
struct npc_lightning_orbs : public ScriptedAI
{
    npc_lightning_orbs(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_TURN, 100ms);

        // Fill the seats that have no Vanessa Lightning Stalker accessory
        if (Vehicle* vehicle = me->GetVehicleKit())
            for (int8 seat = 0; seat < 8; ++seat)
                if (vehicle->HasEmptySeat(seat))
                    if (Creature* stalker = me->SummonCreature(NPC_VANESSA_LIGHTNING_STALKER, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
                        stalker->EnterVehicle(me, seat);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_TURN)
            {
                me->SetFacingTo(Position::NormalizeOrientation(me->GetOrientation() + 0.05233f));
                _events.Repeat(100ms);
            }
        }
    }

private:
    EventMap _events;
};

// 51624 - Vanessa Anchor Bunny JMF
struct npc_vanessa_anchor_bunny : public ScriptedAI
{
    npc_vanessa_anchor_bunny(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_ACHIEVEMENT_TIMER:
                if (!_elixirTime)
                    _elixirTime = GameTime::Now();
                break;
            case ACTION_CHECK_ACHIEVEMENT:
            {
                // Vigorous VanCleef Vindicator: engage Vanessa within 5 minutes of the Nightmare Elixir
                if (!_elixirTime || !me->GetMap()->IsHeroic())
                    break;

                bool inTime = GameTime::Now() - *_elixirTime <= 5min;
                _elixirTime.reset();
                if (!inTime)
                    break;

                AchievementEntry const* achievement = sAchievementStore.LookupEntry(ACHIEVEMENT_VIGOROUS_VANCLEEF_VINDICATOR);
                if (!achievement)
                    break;

                for (MapReference const& ref : me->GetMap()->GetPlayers())
                    if (Player* player = ref.GetSource())
                        if (player->IsWithinDist(me, 200.0f))
                            player->CompletedAchievement(achievement);
                break;
            }
            default:
                break;
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    Optional<TimePoint> _elixirTime;
};

void AddSC_boss_vanessa_vancleef()
{
    RegisterDeadminesCreatureAI(boss_vanessa_vancleef);
    RegisterDeadminesCreatureAI(npc_rope_away);
    RegisterDeadminesCreatureAI(npc_rope_ship);
    RegisterDeadminesCreatureAI(npc_note);
    RegisterDeadminesCreatureAI(npc_vanessa_intro);
    RegisterDeadminesCreatureAI(npc_magma_pull);
    RegisterDeadminesCreatureAI(npc_vanessa_nightmare);
    RegisterDeadminesCreatureAI(npc_icycle_dm);
    RegisterDeadminesCreatureAI(npc_glubtok_dm);
    RegisterDeadminesCreatureAI(npc_helix_dm);
    RegisterDeadminesCreatureAI(npc_mechanical_dm);
    RegisterDeadminesCreatureAI(npc_enraged_worgen_dm);
    RegisterDeadminesCreatureAI(npc_james_dm);
    RegisterDeadminesCreatureAI(npc_lightning_orbs);
    RegisterDeadminesCreatureAI(npc_vanessa_anchor_bunny);
}
