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
#include "shadopan_monastery.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include <array>
#include <cmath>

enum MasterSnowdriftSpells
{
    // Master Snowdrift
    SPELL_FISTS_OF_FURY             = 106853,
    SPELL_PARRY_STANCE              = 106454,
    SPELL_QUIVERING_PALM            = 106422,
    SPELL_TORNADO_KICK              = 106434,
    SPELL_SMOKE_BOMB                = 110444,

    // Master Snowdrift, his mirror images and Fragrant Lotus
    SPELL_BALL_OF_FIRE              = 113760,
    SPELL_BALL_OF_FIRE_DAMAGE       = 106470,

    // Fragrant Lotus
    SPELL_FLYING_KICK               = 106439,

    // Flying Snow
    SPELL_WHIRLING_STEEL_FOCUS      = 106699,
    SPELL_WHIRLING_STEEL            = 106646
};

enum MasterSnowdriftEvents
{
    // Gauntlet (runs out of combat)
    EVENT_GAUNTLET_WAVE             = 1,
    EVENT_GAUNTLET_MINIBOSSES,
    EVENT_GAUNTLET_DESCEND,
    EVENT_GAUNTLET_CHECK_WIPE,

    // Master Snowdrift
    EVENT_TORNADO_KICK,
    EVENT_FISTS_OF_FURY,
    EVENT_DISAPPEAR,
    EVENT_BALL_OF_FIRE,
    EVENT_PHASE_THREE,
    EVENT_PARRY_STANCE,
    EVENT_QUIVERING_PALM,

    // Fragrant Lotus
    EVENT_LOTUS_BALL_OF_FIRE,
    EVENT_FLYING_KICK,

    // Flying Snow
    EVENT_WHIRLING_STEEL_START,
    EVENT_WHIRLING_STEEL_CHANGE,
    EVENT_WHIRLING_STEEL_STOP,

    // Ball of Fire
    EVENT_BALL_OF_FIRE_DAMAGE
};

enum MasterSnowdriftPhases
{
    PHASE_GAUNTLET                  = 0,
    PHASE_FIGHT_ONE,
    PHASE_FIGHT_SMOKE,
    PHASE_FIGHT_THREE
};

enum MasterSnowdriftPoints
{
    POINT_BEGIN_EVENT               = 1,
    POINT_PHASE_FIGHT,
    POINT_NOVICE_JUMP,
    POINT_NOVICE_DEFEATED,
    POINT_NOVICE_WAITING,
    POINT_MINIBOSS_JUMP,
    POINT_MINIBOSS_DEFEATED,
    POINT_BALL_OF_FIRE_END
};

enum MasterSnowdriftMisc
{
    NOVICE_WAVES                    = 5,
    NOVICES_PER_WAVE                = 5,
    NOVICES_LAST_WAVE               = 4,
    NOVICE_COUNT                    = 24,
    MINIBOSS_COUNT                  = 2,
    WHIRLING_STEEL_CHANGES          = 5
};

// Where Snowdrift watches the gauntlet, and the stage he descends to for the fight
Position const SnowdriftEventPos    = { 3680.56f, 3045.27f, 816.20f, 0.0f };
Position const SnowdriftFightPos    = { 3713.60f, 3091.87f, 817.31f, 0.0f };

std::array<Position, NOVICES_PER_WAVE> const NoviceSpawnPos =
{{
    { 3708.56f, 3039.60f, 816.28f, 0.0f },
    { 3699.19f, 3049.62f, 816.28f, 0.0f },
    { 3688.03f, 3055.68f, 816.28f, 0.0f },
    { 3675.10f, 3066.98f, 816.28f, 0.0f },
    { 3668.95f, 3070.81f, 816.28f, 0.0f }
}};

Position const FragrantLotusSpawnPos    = { 3683.72f, 3053.94f, 816.28f, 0.0f };
Position const FlyingSnowSpawnPos       = { 3687.77f, 3051.30f, 816.28f, 0.0f };

// Master Snowdrift reappears on one of these spots, his two mirror images on the others
std::array<Position, 3> const SmokePos =
{{
    { 3683.37f, 3087.65f, 815.70f, 0.0f },
    { 3719.41f, 3062.31f, 815.70f, 1.88f },
    { 3718.04f, 3097.97f, 817.40f, 4.06f }
}};

// The pupils leap from the benches down into the court
float const NoviceJumpDist          = 40.0f;
float const NoviceJumpAngle         = 4.0f;
float const MinibossJumpDist        = 30.0f;
float const MinibossJumpAngle       = 4.23f;

// The court markers (56397) are sorted into rings around the court center
float const MinibossRingMin         = 5.0f;
float const MinibossRingMax         = 15.0f;
float const DefeatedRingMax         = 17.5f;
float const WaitingRingMax          = 25.0f;

namespace
{
void DefeatPupil(Creature* pupil)
{
    pupil->SetReactState(REACT_PASSIVE);
    pupil->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
    pupil->SetUninteractible(true);
    pupil->SetFaction(FACTION_FRIENDLY);
    pupil->InterruptNonMeleeSpells(false);
    pupil->AttackStop();
    pupil->CombatStop(true);
    pupil->GetMotionMaster()->Clear();
}

Position LandingPos(Creature const* creature, float dist, float angle)
{
    float x = creature->GetPositionX() + dist * std::cos(angle);
    float y = creature->GetPositionY() + dist * std::sin(angle);
    float z = creature->GetMap()->GetHeight(creature->GetPhaseShift(), x, y, creature->GetPositionZ());
    return Position(x, y, z);
}

void ReportToSnowdrift(Creature* pupil, int32 action)
{
    if (InstanceScript* instance = pupil->GetInstanceScript())
        if (Creature* snowdrift = instance->GetCreature(BOSS_MASTER_SNOWDRIFT))
            if (snowdrift->IsAIEnabled())
                snowdrift->AI()->SetGUID(pupil->GetGUID(), action);
}
}

// 56541 - Master Snowdrift
struct boss_master_snowdrift : public BossAI
{
    boss_master_snowdrift(Creature* creature) : BossAI(creature, BOSS_MASTER_SNOWDRIFT), _gauntletStarted(false), _phase(PHASE_GAUNTLET),
        _wave(0), _novicesDefeated(0), _minibossesDefeated(0) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        if (!me->HasUnitState(UNIT_STATE_EVADE))
            ReturnToEventPos();
    }

    void Reset() override
    {
        _Reset();
        _gauntletEvents.Reset();
        _gauntletStarted = false;
        _phase = PHASE_GAUNTLET;
        _wave = 0;
        _novicesDefeated = 0;
        _minibossesDefeated = 0;
        _defeatedPositions.clear();
        _waitingPositions.clear();
        _minibossPositions.clear();

        // Snowdrift watches his pupils from the balcony; he only becomes hostile once both of his best pupils are beaten
        me->SetHomePosition(SnowdriftEventPos.GetPositionX(), SnowdriftEventPos.GetPositionY(), SnowdriftEventPos.GetPositionZ(),
            SnowdriftEventPos.GetAbsoluteAngle(SnowdriftCourtCenter));
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->SetVisible(true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_phase != PHASE_GAUNTLET)
        {
            BossAI::MoveInLineOfSight(who);
            return;
        }

        if (_gauntletStarted || instance->GetBossState(BOSS_MASTER_SNOWDRIFT) == DONE)
            return;

        Player* player = who->ToPlayer();
        if (!player || player->IsGameMaster() || !player->IsAlive() || !me->IsWithinDistInMap(player, 45.0f))
            return;

        StartGauntlet();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        _gauntletEvents.Reset();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_TORNADO_KICK, 7500ms, 12500ms);
        events.ScheduleEvent(EVENT_FISTS_OF_FURY, 5s, 10s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->SetVisible(true);
        BossAI::EnterEvadeMode(why);
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        me->SetFacingToPoint(SnowdriftCourtCenter);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        Creature* pupil = ObjectAccessor::GetCreature(*me, guid);
        if (!pupil || _phase != PHASE_GAUNTLET)
            return;

        switch (id)
        {
            case ACTION_SNOWDRIFT_NOVICE_DEFEATED:
            {
                if (!_defeatedPositions.empty())
                    SendPupilTo(pupil, Trinity::Containers::SelectRandomContainerElement(_defeatedPositions), POINT_NOVICE_DEFEATED, true);

                if (++_novicesDefeated < NOVICE_COUNT)
                    break;

                // All novices are beaten: they line up around the court to watch the two senior pupils
                std::vector<ObjectGuid> waiting = _waitingPositions;
                Trinity::Containers::RandomShuffle(waiting);
                size_t index = 0;
                for (ObjectGuid const& summonGuid : summons)
                {
                    if (waiting.empty())
                        break;
                    Creature* novice = ObjectAccessor::GetCreature(*me, summonGuid);
                    if (!novice || novice->GetEntry() != NPC_SHADO_PAN_NOVICE)
                        continue;
                    SendPupilTo(novice, waiting[index++ % waiting.size()], POINT_NOVICE_WAITING, true);
                }

                _gauntletEvents.ScheduleEvent(EVENT_GAUNTLET_MINIBOSSES, 1s, 2s);
                break;
            }
            case ACTION_SNOWDRIFT_MINIBOSS_DEFEATED:
                if (!_minibossPositions.empty())
                    SendPupilTo(pupil, Trinity::Containers::SelectRandomContainerElement(_minibossPositions), POINT_MINIBOSS_DEFEATED, false);
                else
                    pupil->SetFacingToPoint(SnowdriftCourtCenter);

                if (++_minibossesDefeated >= MINIBOSS_COUNT)
                    _gauntletEvents.ScheduleEvent(EVENT_GAUNTLET_DESCEND, 1s, 2s);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_BEGIN_EVENT:
                me->SetFacingToPoint(SnowdriftCourtCenter);
                break;
            case POINT_PHASE_FIGHT:
                me->SetFacingToPoint(SnowdriftCourtCenter);
                me->SetFaction(FACTION_MONSTER);
                me->SetReactState(REACT_AGGRESSIVE);
                _phase = PHASE_FIGHT_ONE;
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase != PHASE_FIGHT_ONE || !me->HealthBelowPctDamaged(70, damage))
            return;

        // Snowdrift vanishes in a cloud of smoke; he stays in combat so the fight does not reset
        _phase = PHASE_FIGHT_SMOKE;
        events.Reset();
        me->InterruptNonMeleeSpells(false);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        DoCastSelf(SPELL_SMOKE_BOMB, true);
        me->SetVisible(false); // two seconds, so the clients drop their target on him
        events.ScheduleEvent(EVENT_DISAPPEAR, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
        {
            UpdateGauntlet(diff);
            return;
        }

        BossAI::UpdateAI(diff);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_TORNADO_KICK:
                DoCastSelf(SPELL_TORNADO_KICK);
                events.Repeat(7500ms, 12500ms);
                break;
            case EVENT_FISTS_OF_FURY:
                if (Unit* victim = me->GetVictim())
                    me->SetFacingToObject(victim);
                DoCastSelf(SPELL_FISTS_OF_FURY);
                events.Repeat(5s, 10s);
                break;
            case EVENT_DISAPPEAR:
            {
                std::array<uint8, 3> order = { 0, 1, 2 };
                Trinity::Containers::RandomShuffle(order);

                // The first spot is Snowdrift's, his mirror images take the two others
                Position const& bossPos = SmokePos[order[0]];
                me->NearTeleportTo(bossPos.GetPositionX(), bossPos.GetPositionY(), bossPos.GetPositionZ(), bossPos.GetOrientation());
                me->SetVisible(true);
                DoCastSelf(SPELL_SMOKE_BOMB, true);

                for (uint8 i = 1; i < order.size(); ++i)
                    if (Creature* clone = me->SummonCreature(NPC_SNOWDRIFT_CLONE, SmokePos[order[i]]))
                        clone->CastSpell(clone, SPELL_SMOKE_BOMB, true);

                events.ScheduleEvent(EVENT_BALL_OF_FIRE, 2500ms, 5s);
                events.ScheduleEvent(EVENT_PHASE_THREE, 10s, 15s);
                break;
            }
            case EVENT_BALL_OF_FIRE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    me->SetFacingToObject(target);
                    DoCastSelf(SPELL_BALL_OF_FIRE);
                }
                events.Repeat(2500ms, 5s);
                break;
            case EVENT_PHASE_THREE:
                _phase = PHASE_FIGHT_THREE;
                events.CancelEvent(EVENT_BALL_OF_FIRE);
                summons.DespawnEntry(NPC_SNOWDRIFT_CLONE);
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_PARRY_STANCE, 10s, 15s);
                events.ScheduleEvent(EVENT_QUIVERING_PALM, 5s, 10s);
                break;
            case EVENT_PARRY_STANCE:
                DoCastSelf(SPELL_PARRY_STANCE);
                events.Repeat(10s, 15s);
                break;
            case EVENT_QUIVERING_PALM:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_QUIVERING_PALM);
                events.Repeat(5s, 10s);
                break;
            default:
                break;
        }
    }

private:
    void ReturnToEventPos()
    {
        if (me->GetExactDist(&SnowdriftEventPos) > 1.0f)
        {
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MovePoint(POINT_BEGIN_EVENT, SnowdriftEventPos);
        }
        else
            me->SetFacingToPoint(SnowdriftCourtCenter);
    }

    void StartGauntlet()
    {
        _gauntletStarted = true;
        instance->SetBossState(BOSS_MASTER_SNOWDRIFT, SPECIAL);
        CollectCourtPositions();

        _gauntletEvents.ScheduleEvent(EVENT_GAUNTLET_WAVE, 16s);
        _gauntletEvents.ScheduleEvent(EVENT_GAUNTLET_CHECK_WIPE, 3s);
    }

    void CollectCourtPositions()
    {
        std::list<Creature*> markers;
        me->GetCreatureListWithEntryInGrid(markers, NPC_SNOWDRIFT_POSITION, 80.0f);
        for (Creature* marker : markers)
        {
            float dist = marker->GetExactDist(&SnowdriftCourtCenter);
            if (dist > MinibossRingMin && dist < MinibossRingMax)
                _minibossPositions.push_back(marker->GetGUID());
            else if (dist > MinibossRingMax && dist < DefeatedRingMax)
                _defeatedPositions.push_back(marker->GetGUID());
            else if (dist > DefeatedRingMax && dist < WaitingRingMax)
                _waitingPositions.push_back(marker->GetGUID());
        }
    }

    void SendPupilTo(Creature* pupil, ObjectGuid const& markerGuid, uint32 pointId, bool jump)
    {
        Creature* marker = ObjectAccessor::GetCreature(*me, markerGuid);
        if (!marker)
            return;

        Position pos = marker->GetPosition();
        pos.SetOrientation(pos.GetAbsoluteAngle(SnowdriftCourtCenter));
        pupil->SetHomePosition(pos);
        if (jump)
            pupil->GetMotionMaster()->MoveJump(pos, 20.0f, 10.0f, pointId);
        else
            pupil->GetMotionMaster()->MovePoint(pointId, pos);
    }

    bool HasAlivePlayer() const
    {
        bool alive = false;
        instance->instance->DoOnPlayers([&alive](Player const* player)
        {
            if (player->IsAlive() && !player->IsGameMaster())
                alive = true;
        });
        return alive;
    }

    void UpdateGauntlet(uint32 diff)
    {
        if (!_gauntletStarted)
            return;

        _gauntletEvents.Update(diff);

        while (uint32 eventId = _gauntletEvents.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GAUNTLET_WAVE:
                {
                    // Five waves of novices, the last one has four (24 in total)
                    uint8 count = _wave == NOVICE_WAVES - 1 ? NOVICES_LAST_WAVE : NOVICES_PER_WAVE;
                    for (uint8 i = 0; i < count; ++i)
                        me->SummonCreature(NPC_SHADO_PAN_NOVICE, NoviceSpawnPos[i]);

                    if (++_wave < NOVICE_WAVES)
                        _gauntletEvents.Repeat(12500ms, 17500ms);
                    break;
                }
                case EVENT_GAUNTLET_MINIBOSSES:
                    me->SummonCreature(NPC_FRAGRANT_LOTUS, FragrantLotusSpawnPos);
                    me->SummonCreature(NPC_FLYING_SNOW, FlyingSnowSpawnPos);
                    break;
                case EVENT_GAUNTLET_DESCEND:
                    me->GetMotionMaster()->MovePoint(POINT_PHASE_FIGHT, SnowdriftFightPos);
                    break;
                case EVENT_GAUNTLET_CHECK_WIPE:
                    if (!HasAlivePlayer())
                    {
                        // Everyone died or left: the pupils go away and the gauntlet starts over
                        Reset();
                        ReturnToEventPos();
                        return;
                    }
                    _gauntletEvents.Repeat(3s);
                    break;
                default:
                    break;
            }
        }
    }

    EventMap _gauntletEvents;
    bool _gauntletStarted;
    uint8 _phase;
    uint8 _wave;
    uint8 _novicesDefeated;
    uint8 _minibossesDefeated;
    std::vector<ObjectGuid> _defeatedPositions;
    std::vector<ObjectGuid> _waitingPositions;
    std::vector<ObjectGuid> _minibossPositions;
};

// 56395 - Shado-Pan Novice
struct npc_snowdrift_novice : public ScriptedAI
{
    npc_snowdrift_novice(Creature* creature) : ScriptedAI(creature), _defeated(false) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->GetMotionMaster()->MoveJump(LandingPos(me, NoviceJumpDist, NoviceJumpAngle), 20.0f, 10.0f, POINT_NOVICE_JUMP);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_NOVICE_JUMP:
                if (_defeated)
                    break;
                if (Player* target = me->SelectNearestPlayer(100.0f))
                    if (me->IsValidAttackTarget(target))
                        AttackStart(target);
                break;
            case POINT_NOVICE_DEFEATED:
            case POINT_NOVICE_WAITING:
                me->SetFacingToPoint(SnowdriftCourtCenter);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        // The novices are not killed: they yield and go sit at the edge of the court
        damage = 0;
        _defeated = true;
        DefeatPupil(me);
        ReportToSnowdrift(me, ACTION_SNOWDRIFT_NOVICE_DEFEATED);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_defeated)
            return;

        UpdateVictim();
    }

private:
    bool _defeated;
};

// 56472 - Fragrant Lotus, 56473 - Flying Snow
struct npc_snowdrift_miniboss : public ScriptedAI
{
    npc_snowdrift_miniboss(Creature* creature) : ScriptedAI(creature), _defeated(false), _whirlChanges(0) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->GetMotionMaster()->MoveJump(LandingPos(me, MinibossJumpDist, MinibossJumpAngle), 20.0f, 10.0f, POINT_MINIBOSS_JUMP);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_MINIBOSS_JUMP && !_defeated)
        {
            if (Player* target = me->SelectNearestPlayer(100.0f))
                if (me->IsValidAttackTarget(target))
                    AttackStart(target);
        }
        else if (type == POINT_MOTION_TYPE && id == POINT_MINIBOSS_DEFEATED)
            me->SetFacingToPoint(SnowdriftCourtCenter);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_FRAGRANT_LOTUS)
        {
            _events.ScheduleEvent(EVENT_LOTUS_BALL_OF_FIRE, 1s);
            _events.ScheduleEvent(EVENT_FLYING_KICK, 1s);
        }
        else
            _events.ScheduleEvent(EVENT_WHIRLING_STEEL_START, 1s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        StopWhirling();
        _events.Reset();
        ScriptedAI::EnterEvadeMode(why);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        damage = 0;
        _defeated = true;
        _events.Reset();
        StopWhirling();
        DefeatPupil(me);
        ReportToSnowdrift(me, ACTION_SNOWDRIFT_MINIBOSS_DEFEATED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_defeated || !UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_LOTUS_BALL_OF_FIRE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    {
                        me->SetFacingToObject(target);
                        DoCastSelf(SPELL_BALL_OF_FIRE);
                    }
                    _events.Repeat(10s);
                    break;
                case EVENT_FLYING_KICK:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_FLYING_KICK);
                    _events.Repeat(10s);
                    break;
                case EVENT_WHIRLING_STEEL_START:
                    _whirlChanges = 0;
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    DoCastSelf(SPELL_WHIRLING_STEEL, true);
                    [[fallthrough]];
                case EVENT_WHIRLING_STEEL_CHANGE:
                    // Flying Snow spins after one player after another
                    ClearFocus();
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    {
                        me->AddAura(SPELL_WHIRLING_STEEL_FOCUS, target);
                        _focusGuid = target->GetGUID();
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveChase(target);
                    }
                    if (++_whirlChanges < WHIRLING_STEEL_CHANGES)
                        _events.ScheduleEvent(EVENT_WHIRLING_STEEL_CHANGE, 2s);
                    else
                        _events.ScheduleEvent(EVENT_WHIRLING_STEEL_STOP, 2s);
                    break;
                case EVENT_WHIRLING_STEEL_STOP:
                    StopWhirling();
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        AttackStart(target);
                    _events.ScheduleEvent(EVENT_WHIRLING_STEEL_START, 10s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ClearFocus()
    {
        if (Unit* focus = ObjectAccessor::GetUnit(*me, _focusGuid))
            focus->RemoveAurasDueToSpell(SPELL_WHIRLING_STEEL_FOCUS, me->GetGUID());
        _focusGuid.Clear();
    }

    void StopWhirling()
    {
        ClearFocus();
        me->RemoveAurasDueToSpell(SPELL_WHIRLING_STEEL);
    }

    EventMap _events;
    bool _defeated;
    uint8 _whirlChanges;
    ObjectGuid _focusGuid;
};

// 56713 - Master Snowdrift (mirror image)
struct npc_snowdrift_clone : public ScriptedAI
{
    npc_snowdrift_clone(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.ScheduleEvent(EVENT_BALL_OF_FIRE, 2500ms, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_BALL_OF_FIRE)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            {
                me->SetFacingToObject(target);
                DoCastSelf(SPELL_BALL_OF_FIRE);
            }
            _events.Repeat(2500ms, 5s);
        }
    }

private:
    EventMap _events;
};

// 59225 - Ball of Fire
struct npc_snowdrift_ball_of_fire : public ScriptedAI
{
    npc_snowdrift_ball_of_fire(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The ball rolls straight ahead until it hits a wall, burning whoever stands in its way
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MovePoint(POINT_BALL_OF_FIRE_END, me->GetFirstCollisionPosition(100.0f, 0.0f), false);
        me->DespawnOrUnsummon(20s);
        _events.ScheduleEvent(EVENT_BALL_OF_FIRE_DAMAGE, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_BALL_OF_FIRE_END)
            me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_BALL_OF_FIRE_DAMAGE)
        {
            if (Player* target = me->SelectNearestPlayer(1.0f))
                if (me->IsValidAttackTarget(target))
                    DoCast(target, SPELL_BALL_OF_FIRE_DAMAGE, true);
            _events.Repeat(500ms);
        }
    }

private:
    EventMap _events;
};

void AddSC_boss_master_snowdrift()
{
    RegisterShadopanMonasteryCreatureAI(boss_master_snowdrift);
    RegisterShadopanMonasteryCreatureAI(npc_snowdrift_novice);
    RegisterShadopanMonasteryCreatureAI(npc_snowdrift_miniboss);
    RegisterShadopanMonasteryCreatureAI(npc_snowdrift_clone);
    RegisterShadopanMonasteryCreatureAI(npc_snowdrift_ball_of_fire);
}
