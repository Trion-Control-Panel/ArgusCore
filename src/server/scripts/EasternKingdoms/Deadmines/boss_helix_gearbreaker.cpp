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

#include "ScriptMgr.h"
#include "deadmines.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

enum HelixSpells
{
    // Helix
    SPELL_OAFGUARD                  = 90546,
    SPELL_HELIX_RIDE                = 88337,
    SPELL_THROW_BOMB                = 88264,
    SPELL_CHEST_BOMB                = 88352,
    SPELL_CHEST_BOMB_DAMAGE         = 88250,

    // Lumbering Oaf
    SPELL_RIDE_VEHICLE_HARDCODED    = 46598,
    SPELL_OAF_SMASH                 = 88300,

    // Sticky Bomb
    SPELL_STICKY_BOMB_EXPLODE       = 95500,
    SPELL_ARMING_VISUAL_YELLOW      = 88315,
    SPELL_ARMING_VISUAL_ORANGE      = 88316,
    SPELL_ARMING_VISUAL_RED         = 88317,
    SPELL_BOMB_ARMED_STATE          = 88319
};

enum HelixEvents
{
    // Helix
    EVENT_CHEST_BOMB                = 1,
    EVENT_THROW_BOMB,
    EVENT_NO_OAF,
    EVENT_HELIX_RIDE,

    // Lumbering Oaf
    EVENT_OAF_GRAB,
    EVENT_OAF_MOUNT_PLAYER,
    EVENT_OAF_MOVE_TO_POINT,

    // Sticky Bomb
    EVENT_BOMB_ARM_YELLOW,
    EVENT_BOMB_ARM_ORANGE,
    EVENT_BOMB_ARM_RED,
    EVENT_BOMB_ARMED,
    EVENT_BOMB_EXPLODE,
    EVENT_BOMB_DESPAWN,

    // Helix' Crew
    EVENT_CREW_THROW_BOMB
};

enum HelixTexts
{
    // Helix
    SAY_HELIX_DEATH                 = 0,
    SAY_HELIX_EVADE                 = 1,
    SAY_HELIX_NO_OAF                = 2,
    SAY_HELIX_AGGRO                 = 5,

    // Lumbering Oaf
    SAY_OAF_GRAB_1                  = 0,
    SAY_OAF_GRAB_2                  = 1
};

enum HelixMisc
{
    ACTION_OAF_DEAD                 = 1,
    POINT_OAF_START                 = 1,
    POINT_OAF_SMASH                 = 2,
    SEAT_OAF_HELIX                  = 0,
    SEAT_OAF_PLAYER                 = 1
};

Position const OafStartPos      = { -289.809f, -527.215f, 49.8021f, 0.0f };
Position const OafSmashPos      = { -289.587f, -489.575f, 49.9126f, 0.0f };

Position const HelixCrewSpawnPos[] =
{
    { -281.68f, -504.10f, 60.51f, 4.75f },
    { -284.71f, -504.13f, 60.42f, 4.72f },
    { -288.65f, -503.74f, 60.38f, 4.64f },
    { -293.88f, -503.90f, 60.07f, 4.77f }
};

Position const MineRatSpawnPos[] =
{
    { -303.193481f, -486.287140f, 49.185917f, 2.152038f },
    { -300.496674f, -490.433746f, 49.073387f, 5.243889f },
    { -298.689301f, -486.994995f, 48.893055f, 0.950859f },
    { -301.923676f, -486.674591f, 49.081684f, 2.677864f },
    { -296.066345f, -488.150177f, 48.917435f, 2.657793f }
};

// 47296 - Helix Gearbreaker
struct boss_helix_gearbreaker : public BossAI
{
    boss_helix_gearbreaker(Creature* creature) : BossAI(creature, BOSS_HELIX_GEARBREAKER), _oafDead(false) { }

    void Reset() override
    {
        _Reset();
        _oafDead = false;
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetUninteractible(true);

        // Vehicle accessories are installed after the AI, give them a moment before looking at the Oaf
        me->m_Events.AddEventAtOffset([this]()
        {
            if (me->IsAlive() && !me->IsInCombat())
                RideOaf();
        }, 1s);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_HELIX_AGGRO);
        DoZoneInCombat();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_THROW_BOMB, 3s);

        if (Creature* oaf = me->GetVehicleCreatureBase())
            DoZoneInCombat(oaf);

        if (IsHeroic())
        {
            for (Position const& pos : HelixCrewSpawnPos)
                me->SummonCreature(NPC_HELIX_CREW, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
            events.ScheduleEvent(EVENT_HELIX_RIDE, 0s);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(SAY_HELIX_DEATH);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        Talk(SAY_HELIX_EVADE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_OAF_DEAD || _oafDead)
            return;

        _oafDead = true;
        events.ScheduleEvent(EVENT_NO_OAF, 100ms);
        events.RescheduleEvent(EVENT_THROW_BOMB, 3s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_CHEST_BOMB, 5s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_THROW_BOMB:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                    me->CastSpell(target, SPELL_THROW_BOMB, TRIGGERED_IGNORE_CASTER_MOUNTED_OR_ON_VEHICLE);
                events.Repeat(3s);
                break;
            case EVENT_CHEST_BOMB:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                {
                    std::string emote = "Helix attaches a bomb to " + target->GetName() + "'s chest.";
                    me->TextEmote(emote, target, true);
                    me->AddAura(SPELL_CHEST_BOMB, target);
                }
                events.Repeat(11s);
                break;
            case EVENT_NO_OAF:
                me->SetUninteractible(false);
                me->RemoveAurasDueToSpell(SPELL_OAFGUARD);
                Talk(SAY_HELIX_NO_OAF);
                break;
            case EVENT_HELIX_RIDE:
            {
                std::list<Player*> players;
                me->GetPlayerListInGrid(players, 150.0f);
                for (Player* player : players)
                    me->CastSpell(player, SPELL_HELIX_RIDE, true);
                events.Repeat(1min);
                break;
            }
            default:
                break;
        }
    }

private:
    void RideOaf()
    {
        if (me->GetVehicleBase())
            return;

        Creature* oaf = instance->GetCreature(DATA_LUMBERING_OAF);
        if (!oaf || !oaf->IsAlive())
            oaf = me->FindNearestCreature(NPC_LUMBERING_OAF, 30.0f);
        if (!oaf)
            return;

        Vehicle* vehicle = oaf->GetVehicleKit();
        if (!vehicle)
            return;

        // The Oaf may already carry Helix as a vehicle accessory; a second static Helix is a duplicate
        if (Unit* passenger = vehicle->GetPassenger(SEAT_OAF_HELIX))
        {
            if (passenger != me && passenger->GetEntry() == NPC_HELIX_GEARBREAKER)
            {
                me->DespawnOrUnsummon();
                return;
            }
        }

        me->CastSpell(oaf, SPELL_RIDE_VEHICLE_HARDCODED, true);
    }

    bool _oafDead;
};

// 47297 - Lumbering Oaf
struct npc_lumbering_oaf : public ScriptedAI
{
    npc_lumbering_oaf(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_AGGRESSIVE);
        DespawnBunny();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoZoneInCombat();
        if (Unit* helix = GetHelix())
            if (Creature* creature = helix->ToCreature())
                DoZoneInCombat(creature);
        _events.ScheduleEvent(EVENT_OAF_GRAB, 5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DespawnBunny();
        if (Unit* helix = GetHelix())
            if (Creature* creature = helix->ToCreature())
                if (creature->IsAIEnabled())
                    creature->AI()->DoAction(ACTION_OAF_DEAD);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        DespawnBunny();
        ScriptedAI::EnterEvadeMode(why);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_OAF_START:
            {
                Creature* bunny = ObjectAccessor::GetCreature(*me, _bunnyGUID);
                Position const& target = bunny ? bunny->GetPosition() : OafSmashPos;
                me->GetMotionMaster()->MoveCharge(target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), SPEED_CHARGE, POINT_OAF_SMASH);
                break;
            }
            case POINT_OAF_SMASH:
                if (Vehicle* vehicle = me->GetVehicleKit())
                    if (Unit* passenger = vehicle->GetPassenger(SEAT_OAF_PLAYER))
                        passenger->ExitVehicle();

                DoCastSelf(SPELL_OAF_SMASH);
                for (Position const& pos : MineRatSpawnPos)
                    me->SummonCreature(NPC_MINE_RAT, pos, TEMPSUMMON_TIMED_DESPAWN, 6min);

                DespawnBunny();
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* victim = me->SelectVictim())
                    AttackStart(victim);
                _events.ScheduleEvent(EVENT_OAF_GRAB, 17s);
                break;
            default:
                break;
        }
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
            switch (eventId)
            {
                case EVENT_OAF_GRAB:
                    Talk(SAY_OAF_GRAB_1);
                    Talk(SAY_OAF_GRAB_2);
                    DespawnBunny();
                    if (Creature* bunny = me->SummonCreature(NPC_GENERAL_PURPOSE_BUNNY_JMF, OafSmashPos, TEMPSUMMON_TIMED_DESPAWN, 1min))
                    {
                        bunny->SetUninteractible(true);
                        _bunnyGUID = bunny->GetGUID();
                    }
                    _events.ScheduleEvent(EVENT_OAF_MOUNT_PLAYER, 500ms);
                    break;
                case EVENT_OAF_MOUNT_PLAYER:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                        target->CastSpell(me, SPELL_RIDE_VEHICLE_HARDCODED, true);
                    _events.ScheduleEvent(EVENT_OAF_MOVE_TO_POINT, 500ms);
                    break;
                case EVENT_OAF_MOVE_TO_POINT:
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(POINT_OAF_START, OafStartPos);
                    break;
                default:
                    break;
            }
        }
    }

private:
    Unit* GetHelix() const
    {
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(SEAT_OAF_HELIX))
                if (passenger->GetEntry() == NPC_HELIX_GEARBREAKER)
                    return passenger;

        return _instance ? _instance->GetCreature(BOSS_HELIX_GEARBREAKER) : nullptr;
    }

    void DespawnBunny()
    {
        if (Creature* bunny = ObjectAccessor::GetCreature(*me, _bunnyGUID))
            bunny->DespawnOrUnsummon();
        _bunnyGUID.Clear();
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _bunnyGUID;
};

// 47314 - Sticky Bomb
struct npc_sticky_bomb : public ScriptedAI
{
    npc_sticky_bomb(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.ScheduleEvent(EVENT_BOMB_ARM_YELLOW, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BOMB_ARM_YELLOW:
                    DoCastSelf(SPELL_ARMING_VISUAL_YELLOW);
                    _events.ScheduleEvent(EVENT_BOMB_ARM_ORANGE, 700ms);
                    break;
                case EVENT_BOMB_ARM_ORANGE:
                    DoCastSelf(SPELL_ARMING_VISUAL_ORANGE);
                    _events.ScheduleEvent(EVENT_BOMB_ARM_RED, 600ms);
                    break;
                case EVENT_BOMB_ARM_RED:
                    DoCastSelf(SPELL_ARMING_VISUAL_RED);
                    _events.ScheduleEvent(EVENT_BOMB_ARMED, 500ms);
                    break;
                case EVENT_BOMB_ARMED:
                    DoCastSelf(SPELL_BOMB_ARMED_STATE);
                    _events.ScheduleEvent(EVENT_BOMB_EXPLODE, 400ms);
                    break;
                case EVENT_BOMB_EXPLODE:
                    DoCastSelf(SPELL_STICKY_BOMB_EXPLODE);
                    _events.ScheduleEvent(EVENT_BOMB_DESPAWN, 300ms);
                    break;
                case EVENT_BOMB_DESPAWN:
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 49136 - Helix' Crew
struct npc_helix_crew : public ScriptedAI
{
    npc_helix_crew(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        SetCombatMovement(false);
        _events.Reset();
        DoCastSelf(SPELL_ROOT_SELF, true);

        if (Player* victim = me->SelectNearestPlayer(80.0f))
            AttackStartNoMove(victim);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CREW_THROW_BOMB, 5s);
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
            if (eventId == EVENT_CREW_THROW_BOMB)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                    DoCast(target, SPELL_THROW_BOMB);
                _events.Repeat(5s);
            }
        }
    }

private:
    EventMap _events;
};

// 88352 - Chest Bomb
class spell_helix_chest_bomb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CHEST_BOMB_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // The bomb goes off on the single tick at the end of the aura, hurting the bearer's allies around him
        GetTarget()->CastSpell(GetTarget(), SPELL_CHEST_BOMB_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_helix_chest_bomb::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

void AddSC_boss_helix_gearbreaker()
{
    RegisterDeadminesCreatureAI(boss_helix_gearbreaker);
    RegisterDeadminesCreatureAI(npc_lumbering_oaf);
    RegisterDeadminesCreatureAI(npc_sticky_bomb);
    RegisterDeadminesCreatureAI(npc_helix_crew);
    RegisterSpellScript(spell_helix_chest_bomb);
}
