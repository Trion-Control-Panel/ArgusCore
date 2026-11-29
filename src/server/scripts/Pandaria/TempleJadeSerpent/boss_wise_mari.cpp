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
#include "temple_of_jade_serpent.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

enum WiseMariSpells
{
    SPELL_WATER_BUBBLE              = 106062,
    SPELL_CALL_WATER                = 106526,
    SPELL_CORRUPTED_FOUNTAIN        = 106518,
    SPELL_HYDROLANCE_PRECAST        = 115220,
    SPELL_HYDROLANCE_DMG_BOTTOM     = 106267,
    SPELL_HYDROLANCE_VISUAL         = 106055,
    SPELL_HYDROLANCE_DMG            = 106105,
    SPELL_WASH_AWAY                 = 106331,
    SPELL_CORRUPTED_WATERS          = 106778,

    // Corrupt Living Water
    SPELL_SHA_RESIDUE               = 106653
};

enum WiseMariTexts
{
    SAY_INTRO                       = 0,
    SAY_AGGRO                       = 1,
    EMOTE_AGGRO                     = 2,
    SAY_CALL_WATER                  = 3,
    SAY_PHASE_SWITCH                = 4,
    SAY_DEATH                       = 5,
    SAY_KILL                        = 6
};

enum WiseMariEvents
{
    EVENT_CALL_WATER                = 1,
    EVENT_HYDROLANCE_START,
    EVENT_HYDROLANCE,
    EVENT_SWITCH_PHASE_TWO,
    EVENT_WASH_AWAY,
    EVENT_CORRUPTED_WATERS
};

enum WiseMariPhases
{
    PHASE_ONE                       = 1,
    PHASE_TWO                       = 2
};

enum HydrolanceDirections
{
    HYDROLANCE_BOTTOM               = 0,
    HYDROLANCE_LEFT,
    HYDROLANCE_RIGHT,
    HYDROLANCE_MAX
};

constexpr uint8 FountainCount = 4;
constexpr uint8 CorruptLivingWaterDroplets = 4;

std::array<Position, 5> const HydrolanceLeftPositions =
{ {
    { 1061.411f, -2570.721f, 174.2403f },
    { 1058.921f, -2573.487f, 174.2403f },
    { 1055.910f, -2575.674f, 174.2403f },
    { 1052.511f, -2577.188f, 174.2403f },
    { 1048.871f, -2577.961f, 174.2403f }
} };

std::array<Position, 5> const HydrolanceRightPositions =
{ {
    { 1035.333f, -2573.693f, 174.2403f },
    { 1032.795f, -2570.971f, 174.2403f },
    { 1030.878f, -2567.781f, 174.2403f },
    { 1029.667f, -2564.263f, 174.2403f },
    { 1029.213f, -2560.569f, 174.2403f }
} };

std::array<float, HYDROLANCE_MAX> const HydrolanceFacing = { 1.23f, 5.25f, 3.55f };

Position const WiseMariRoomCenter = { 1046.941f, -2560.606f, 174.9552f, 4.33f };

// 56448 - Wise Mari
struct boss_wise_mari : public BossAI
{
    boss_wise_mari(Creature* creature) : BossAI(creature, BOSS_WISE_MARI), _introDone(false), _phase(PHASE_ONE),
        _fountainsCalled(0), _hydrolanceDirection(HYDROLANCE_BOTTOM)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _Reset();
        me->SetCanMelee(false);
        me->SetUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
        me->RemoveAurasDueToSpell(SPELL_WATER_BUBBLE);
        me->RemoveAurasDueToSpell(SPELL_WASH_AWAY);

        std::list<Creature*> fountains;
        me->GetCreatureListWithEntryInGrid(fountains, NPC_FOUNTAIN_STALKER, 50.0f);
        for (Creature* fountain : fountains)
            fountain->RemoveAllAuras();

        _fountains.clear();
        _phase = PHASE_ONE;
        _fountainsCalled = 0;
        _hydrolanceDirection = HYDROLANCE_BOTTOM;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->GetTypeId() == TYPEID_PLAYER && me->IsWithinDist(who, 40.0f))
        {
            _introDone = true;
            Talk(SAY_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        _introDone = true;

        std::list<Creature*> fountains;
        me->GetCreatureListWithEntryInGrid(fountains, NPC_FOUNTAIN_STALKER, 50.0f);
        for (Creature* fountain : fountains)
        {
            fountain->RemoveAllAuras();
            _fountains.push_back(fountain->GetGUID());
        }

        // Droplets left over from the trash in front of the fountain
        std::list<Creature*> droplets;
        me->GetCreatureListWithEntryInGrid(droplets, NPC_CORRUPT_DROPLET, 50.0f);
        for (Creature* droplet : droplets)
            if (droplet->IsSummon())
                droplet->DespawnOrUnsummon();

        DoZoneInCombat();
        DoCastSelf(SPELL_WATER_BUBBLE, true);
        Talk(SAY_AGGRO);
        Talk(EMOTE_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_CALL_WATER, 8s);
        events.ScheduleEvent(EVENT_HYDROLANCE_START, 10s);
        events.ScheduleEvent(EVENT_CORRUPTED_WATERS, 250ms);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Wash Away is channelled while he turns, the rotation must keep going during the cast
        if (me->HasUnitState(UNIT_STATE_CASTING) && _phase != PHASE_TWO)
            return;

        while (uint32 eventId = events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CALL_WATER:
            {
                if (_phase != PHASE_ONE)
                    break;

                Talk(SAY_CALL_WATER);
                if (_fountainsCalled < _fountains.size())
                {
                    if (Creature* fountain = ObjectAccessor::GetCreature(*me, _fountains[_fountainsCalled]))
                    {
                        DoCast(fountain, SPELL_CALL_WATER, true);
                        fountain->CastSpell(fountain, SPELL_CORRUPTED_FOUNTAIN, true);
                    }
                }

                if (++_fountainsCalled >= FountainCount)
                {
                    _phase = PHASE_TWO;
                    events.ScheduleEvent(EVENT_SWITCH_PHASE_TWO, 15s);
                    break;
                }

                events.Repeat(29s, 35s);
                break;
            }
            case EVENT_HYDROLANCE_START:
            {
                if (_phase != PHASE_ONE)
                    break;

                switch (_hydrolanceDirection)
                {
                    case HYDROLANCE_BOTTOM:
                    {
                        std::list<Creature*> stalkers;
                        me->GetCreatureListWithEntryInGrid(stalkers, NPC_SPLASH_STALKER, 50.0f);
                        for (Creature* stalker : stalkers)
                            stalker->CastSpell(stalker, SPELL_HYDROLANCE_PRECAST, true);
                        break;
                    }
                    case HYDROLANCE_LEFT:
                        for (Position const& pos : HydrolanceLeftPositions)
                            me->CastSpell(pos, SPELL_HYDROLANCE_PRECAST, true);
                        break;
                    case HYDROLANCE_RIGHT:
                        for (Position const& pos : HydrolanceRightPositions)
                            me->CastSpell(pos, SPELL_HYDROLANCE_PRECAST, true);
                        break;
                    default:
                        break;
                }

                DoCastSelf(SPELL_HYDROLANCE_VISUAL);
                me->SetFacingTo(HydrolanceFacing[_hydrolanceDirection], true);
                events.ScheduleEvent(EVENT_HYDROLANCE, 5500ms);
                break;
            }
            case EVENT_HYDROLANCE:
            {
                if (_phase != PHASE_ONE)
                    break;

                switch (_hydrolanceDirection)
                {
                    case HYDROLANCE_BOTTOM:
                    {
                        std::list<Creature*> stalkers;
                        me->GetCreatureListWithEntryInGrid(stalkers, NPC_SPLASH_STALKER, 50.0f);
                        for (Creature* stalker : stalkers)
                            stalker->CastSpell(stalker->GetPosition(), SPELL_HYDROLANCE_DMG_BOTTOM, true);
                        break;
                    }
                    case HYDROLANCE_LEFT:
                        for (Position const& pos : HydrolanceLeftPositions)
                            me->CastSpell(pos, SPELL_HYDROLANCE_DMG, true);
                        break;
                    case HYDROLANCE_RIGHT:
                        for (Position const& pos : HydrolanceRightPositions)
                            me->CastSpell(pos, SPELL_HYDROLANCE_DMG, true);
                        break;
                    default:
                        break;
                }

                _hydrolanceDirection = (_hydrolanceDirection + 1) % HYDROLANCE_MAX;
                events.ScheduleEvent(EVENT_HYDROLANCE_START, 10s);
                break;
            }
            case EVENT_SWITCH_PHASE_TWO:
                Talk(SAY_PHASE_SWITCH);
                me->RemoveAurasDueToSpell(SPELL_WATER_BUBBLE);
                DoCastSelf(SPELL_WASH_AWAY, true);
                events.ScheduleEvent(EVENT_WASH_AWAY, 300ms);
                break;
            case EVENT_WASH_AWAY:
            {
                // Wash Away sweeps the room: he keeps turning while channelling it
                float facing = Position::NormalizeOrientation(me->GetOrientation() + float(M_PI) / 48.0f);
                me->SetOrientation(facing);
                me->SetFacingTo(facing, true);
                events.Repeat(300ms);
                break;
            }
            case EVENT_CORRUPTED_WATERS:
                ApplyCorruptedWaters();
                events.Repeat(250ms);
                break;
            default:
                break;
        }
    }

private:
    // The corrupted water covering the floor of the fountain hurts everyone standing in it during the fight
    void ApplyCorruptedWaters()
    {
        me->GetMap()->DoOnPlayers([](Player* player)
        {
            if (!player->IsAlive() || player->IsGameMaster())
                return;

            float dist = player->GetDistance(WiseMariRoomCenter);
            float z = player->GetPositionZ();
            bool inFront = WiseMariRoomCenter.HasInArc(float(M_PI), player);

            bool inUpperWater = ((inFront && dist < 20.0f) || (!inFront && dist < 14.0f)) && z > 174.05f && z < 174.23f;
            bool inLowerWater = dist < 30.0f && z > 170.19f && z < 170.215f;

            if (inUpperWater || inLowerWater)
                player->CastSpell(player, SPELL_CORRUPTED_WATERS, true);
        });
    }

    GuidVector _fountains;
    bool _introDone;
    uint8 _phase;
    uint8 _fountainsCalled;
    uint8 _hydrolanceDirection;
};

// 56511, 59873 - Corrupt Living Water
struct npc_corrupt_living_water : public ScriptedAI
{
    npc_corrupt_living_water(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* killer) override
    {
        for (uint8 i = 0; i < CorruptLivingWaterDroplets; ++i)
        {
            Creature* droplet = me->SummonCreature(NPC_CORRUPT_DROPLET, me->GetRandomNearPosition(4.0f), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
            if (!droplet)
                continue;

            if (killer && droplet->IsValidAttackTarget(killer))
                droplet->AI()->AttackStart(killer);
            else
                droplet->AI()->DoZoneInCombat();
        }

        DoCastSelf(SPELL_SHA_RESIDUE, true);
    }
};

void AddSC_boss_wise_mari()
{
    RegisterTempleOfJadeSerpentCreatureAI(boss_wise_mari);
    RegisterTempleOfJadeSerpentCreatureAI(npc_corrupt_living_water);
}
