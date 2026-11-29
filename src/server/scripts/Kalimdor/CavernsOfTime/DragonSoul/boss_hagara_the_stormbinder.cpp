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
#include "dragon_soul.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum HagaraSpells
{
    SPELL_BERSERK                   = 64238,
    SPELL_ICE_LANCE_DUMMY           = 105269,   // visual spear
    SPELL_TARGET                    = 105285,
    SPELL_ICE_LANCE_MISSILE         = 105313,
    SPELL_ICY_TOMB_AOE              = 104448,
    SPELL_ICY_TOMB_DUMMY            = 104449,
    SPELL_ICY_TOMB                  = 104451,
    SPELL_SHATTERED_ICE             = 105289,
    SPELL_FOCUSED_ASSAULT           = 107851,
    SPELL_FROZEN_TEMPEST            = 105256,
    SPELL_ICICLE                    = 109315,
    SPELL_ICICLE_FALL               = 69428,
    SPELL_ICICLE_AURA               = 92201,
    SPELL_ICE_WAVE                  = 105265,
    SPELL_CRYSTALLINE_TETHER_1      = 105311,
    SPELL_CRYSTALLINE_OVERLOAD_1    = 105312,
    SPELL_WATERY_ENTRENCHMENT       = 110317,
    SPELL_FROSTFLAKE                = 109325,
    SPELL_FROSTFLAKE_SNARE          = 109337,
    SPELL_FEEDBACK                  = 108934,
    SPELL_WATER_SHIELD              = 105409,
    SPELL_CRYSTALLINE_TETHER_2      = 105482,
    SPELL_LIGHTNING_ROD_2           = 109180,   // visual
    SPELL_OVERLOAD_2                = 105481,   // by elemental
    SPELL_LIGHTNING_CONDUIT_DMG     = 105369,
    SPELL_LIGHTNING_CONDUIT_DUMMY_1 = 105367,
    SPELL_STORM_PILLARS             = 109557,
    SPELL_STORM_PILLAR              = 109541,
    SPELL_HAGARA_LIGHTNING_AXES     = 109670,
    SPELL_HAGARA_FROST_AXES         = 109671,

    // Stormborn Myrmidon
    SPELL_SPARK                     = 109368,
    SPELL_CHAIN_LIGHTNING           = 109348,

    // Stormbinder Adept
    SPELL_TORNADO                   = 109443,
    SPELL_TORNADO_VISUAL            = 109444,
    SPELL_TORNADO_AURA              = 109440,
    SPELL_TORNADO_FIXATE            = 109442,

    // Twilight Frost Evoker
    SPELL_BLIZZARD                  = 109360,
    SPELL_FROST_BOLT                = 109334,
    SPELL_SHACKLES_OF_ICE           = 109423,

    // Lieutenant Shara
    SPELL_SHATTER                   = 109393,
    SPELL_FROST_CORRUPTION          = 109333,
    SPELL_FROZEN_GRASP              = 109305,
    SPELL_FROZEN_GRASP_GRIP         = 109307    // cast back at Shara by the target of 109317
};

enum HagaraCreatures
{
    NPC_FROZEN_BINDING_CRYSTAL          = 56136,
    NPC_CRYSTAL_CONDUCTOR               = 56165,
    NPC_ICE_LANCE                       = 56108,
    NPC_ICY_TOMB                        = 55695,
    NPC_ICE_WAVE                        = 56104,
    NPC_BOUND_LIGHTNING_ELEMENTAL       = 56700,
    NPC_HAGARA_TRASH_TWILIGHT_PORTAL    = 57809,

    NPC_STORMBORN_MYRMIDON              = 57817,
    NPC_STORMBINDER_ADEPT               = 57823,
    NPC_TWILIGHT_FROST_EVOKER           = 57807,
    NPC_CORRUPTED_FRAGMENT              = 57819,
    NPC_LIEUTENANT_SHARA                = 57821
};

enum HagaraEvents
{
    EVENT_CHECK_PLAYERS     = 1,
    EVENT_TRASH_WAVE_1,
    EVENT_TRASH_WAVE_1_ADDS,
    EVENT_TRASH_WAVE_2,
    EVENT_TRASH_WAVE_3,
    EVENT_TRASH_WAVE_4,
    EVENT_TRASH_WAVE_5,
    EVENT_TRASH_DONE,
    EVENT_SHATTERED_ICE,
    EVENT_FOCUSED_ASSAULT,
    EVENT_ICY_TOMB,
    EVENT_ICE_LANCE,
    EVENT_FROZEN_TEMPEST_1,
    EVENT_FROZEN_TEMPEST_2,
    EVENT_ICICLE,
    EVENT_ICE_WAVE,
    EVENT_ICE_WAVE_MOVE,
    EVENT_FROSTFLAKE,
    EVENT_ELECTRICAL_STORM_1,
    EVENT_ELECTRICAL_STORM_2,
    EVENT_STORM_PILLARS,
    EVENT_LIGHTNING_CONDUIT,
    EVENT_BERSERK,
    EVENT_WATERY_ENTRENCHMENT,
    EVENT_END_SPECIAL_PHASE,

    // trash
    EVENT_SPARK,
    EVENT_CHAIN_LIGHTNING,
    EVENT_TORNADO,
    EVENT_BLIZZARD,
    EVENT_FROST_BOLT,
    EVENT_SHACKLES_OF_ICE,
    EVENT_SHATTER,
    EVENT_FROST_CORRUPTION,
    EVENT_FROZEN_GRASP
};

enum HagaraMisc
{
    ACTION_START_EVENT      = 1,
    ACTION_ICE_WAVE_MOVE    = 2,
    ACTION_CRYSTAL_DIED     = 3,
    DATA_TRAPPED_PLAYER     = 4,
    DATA_ICE_LANCE_GUID     = 5,
    DATA_CIRCLE_POINT       = 6,
    DATA_MAIN_WAVE          = 7,
    DATA_PHASE              = 8,
    POINT_ICE_WAVE          = 9,
    POINT_ICE_WAVE_MOVE     = 10,

    PHASE_LIGHTNING         = 10,
    PHASE_FROST             = 11
};

Position const HagaraCenterPos = { 13587.4f, 13612.0f, 122.43f, 5.93f };

Position const HagaraPortalPos[3] =
{
    { 13558.625977f, 13582.341797f, 123.49f, 0.90f },   // left
    { 13565.067383f, 13611.850586f, 122.42f, 6.17f },   // center
    { 13560.788086f, 13641.041016f, 123.49f, 5.59f }    // right
};

Position const HagaraIceLancePos[3] =
{
    { 13555.495117f, 13641.369141f, 123.49f, 5.62f },
    { 13561.820313f, 13576.739258f, 123.49f, 0.89f },
    { 13631.335938f, 13604.969727f, 123.49f, 3.05f }
};

Position const HagaraFrozenCrystalPos[4] =
{
    { 13617.5f, 13580.9f, 123.567f, 2.35619f },
    { 13557.4f, 13643.1f, 123.567f, 5.48033f },
    { 13557.7f, 13580.7f, 123.567f, 0.802851f },
    { 13617.3f, 13643.5f, 123.567f, 3.94444f }
};

Position const HagaraConductorPos[8] =
{
    { 13587.3f, 13658.6f, 123.567f, 4.66003f },
    { 13541.8f, 13611.3f, 123.567f, 0.0f },
    { 13587.4f, 13566.8f, 123.567f, 1.48353f },
    { 13633.0f, 13612.1f, 123.567f, 3.14159f },

    // heroic only
    { 13566.260742f, 13589.701172f, 123.49f, 0.79f },
    { 13608.689453f, 13589.539063f, 123.49f, 2.31f },
    { 13608.835938f, 13634.269531f, 123.49f, 3.91f },
    { 13566.288086f, 13634.226563f, 123.49f, 5.46f }
};

// Ice Wave ring: 18 spokes around the platform, each with 5 points from the edge inwards
Position const HagaraCirclePos[18][5] =
{
    // 0
    {
        {13588.195313f, 13560.274414f, 124.480095f, 3.046000f},
        {13588.815430f, 13566.745117f, 123.483849f, 0.0f},
        {13589.292969f, 13571.721680f, 123.483849f, 0.0f},
        {13589.770508f, 13576.699219f, 123.483849f, 0.0f},
        {13590.247070f, 13581.675781f, 123.417847f, 0.0f}
    },
    {
        {13571.882813f, 13563.098633f, 124.480095f, 2.802526f},
        {13574.044922f, 13569.228516f, 123.483849f, 0.0f},
        {13575.708008f, 13573.944336f, 123.483849f, 0.0f},
        {13577.371094f, 13578.659180f, 123.483849f, 0.0f},
        {13579.034180f, 13583.375000f, 123.052773f, 0.0f}
    },
    {
        {13554.680664f, 13572.165039f, 124.480095f, 2.288090f},
        {13559.579102f, 13576.437500f, 123.483849f, 0.0f},
        {13563.346680f, 13579.724609f, 123.483849f, 0.0f},
        {13567.115234f, 13583.011719f, 123.483849f, 0.0f},
        {13570.882813f, 13586.297852f, 123.483849f, 0.0f}
    },
    {
        {13542.881836f, 13585.850586f, 124.480095f, 2.064251f},
        {13548.606445f, 13588.929688f, 123.483849f, 0.0f},
        {13553.009766f, 13591.297852f, 123.483849f, 0.0f},
        {13557.413086f, 13593.666016f, 123.483849f, 0.0f},
        {13561.817383f, 13596.034180f, 123.218773f, 0.0f}
    },
    {
        {13536.680664f, 13603.588867f, 124.480095f, 1.710822f},
        {13543.117188f, 13604.496094f, 123.483849f, 0.0f},
        {13548.068359f, 13605.194336f, 123.483849f, 0.0f},
        {13553.019531f, 13605.891602f, 123.483849f, 0.0f},
        {13557.970703f, 13606.589844f, 123.035400f, 0.0f}
    },
    // 5
    {
        {13536.618164f, 13620.696289f, 124.480095f, 1.472240f},
        {13543.086914f, 13620.056641f, 123.483856f, 0.0f},
        {13548.062500f, 13619.564453f, 123.483856f, 0.0f},
        {13553.038086f, 13619.072266f, 123.483849f, 0.0f},
        {13558.013672f, 13618.581055f, 123.228790f, 0.0f}
    },
    {
        {13542.865234f, 13637.391602f, 124.480095f, 0.953877f},
        {13548.166992f, 13633.630859f, 123.483856f, 0.0f},
        {13552.245117f, 13630.738281f, 123.483849f, 0.0f},
        {13556.323242f, 13627.845703f, 123.483849f, 0.0f},
        {13560.402344f, 13624.953125f, 123.192871f, 0.0f}
    },
    {
        {13553.818359f, 13651.536133f, 124.480095f, 0.569032f},
        {13557.320313f, 13646.060547f, 123.483856f, 0.0f},
        {13560.014648f, 13641.848633f, 123.483849f, 0.0f},
        {13562.708984f, 13637.635742f, 123.483849f, 0.0f},
        {13565.403320f, 13633.423828f, 123.483849f, 0.0f}
    },
    {
        {13570.151367f, 13660.645508f, 124.480095f, 0.282361f},
        {13571.962891f, 13654.403320f, 123.483849f, 0.0f},
        {13573.355469f, 13649.600586f, 123.483849f, 0.0f},
        {13574.749023f, 13644.798828f, 123.483849f, 0.0f},
        {13576.141602f, 13639.997070f, 123.194534f, 0.0f}
    },
    // 9
    {
        {13587.694336f, 13663.437500f, 124.480095f, 6.200338f},
        {13587.156250f, 13656.959961f, 123.483849f, 0.0f},
        {13586.743164f, 13651.976563f, 123.483849f, 0.0f},
        {13586.329102f, 13646.994141f, 123.483849f, 0.0f},
        {13585.915039f, 13642.011719f, 123.132782f, 0.0f}
    },
    {
        {13604.433594f, 13660.982422f, 124.480095f, 5.846913f},
        {13601.686523f, 13655.090820f, 123.483849f, 0.0f},
        {13599.574219f, 13650.559570f, 123.483849f, 0.0f},
        {13597.460938f, 13646.028320f, 123.483849f, 0.0f},
        {13595.348633f, 13641.496094f, 123.442535f, 0.0f}
    },
    {
        {13620.228516f, 13651.585938f, 124.480095f, 5.587738f},
        {13616.063477f, 13646.595703f, 123.483849f, 0.0f},
        {13612.860352f, 13642.756836f, 123.483849f, 0.0f},
        {13609.656250f, 13638.917969f, 123.483849f, 0.0f},
        {13606.453125f, 13635.079102f, 122.912933f, 0.0f}
    },
    {
        {13631.908203f, 13638.895508f, 124.480095f, 5.104725f},
        {13625.902344f, 13636.410156f, 123.483849f, 0.0f},
        {13621.282227f, 13634.498047f, 123.483849f, 0.0f},
        {13616.662109f, 13632.586914f, 123.483849f, 0.0f},
        {13612.041992f, 13630.674805f, 123.483849f, 0.0f},
    },
    {
        {13638.326172f, 13621.443359f, 124.480095f, 4.802349f},
        {13631.852539f, 13620.859375f, 123.483849f, 0.0f},
        {13626.873047f, 13620.410156f, 123.483849f, 0.0f},
        {13621.892578f, 13619.960938f, 123.483849f, 0.0f},
        {13616.913086f, 13619.511719f, 123.314667f, 0.0f},
    },
    // 14
    {
        {13638.371094f, 13604.269531f, 124.480095f, 4.539246f},
        {13631.968750f, 13605.389648f, 123.483856f, 0.0f},
        {13627.042969f, 13606.250977f, 123.483849f, 0.0f},
        {13622.118164f, 13607.112305f, 123.483849f, 0.0f},
        {13617.192383f, 13607.973633f, 123.031342f, 0.0f}
    },
    {
        {13632.013672f, 13586.010742f, 124.480095f, 4.068014f},
        {13626.817383f, 13589.915039f, 123.483856f, 0.0f},
        {13622.819336f, 13592.918945f, 123.483856f, 0.0f},
        {13618.822266f, 13595.921875f, 123.483849f, 0.0f},
        {13614.825195f, 13598.925781f, 123.286789f, 0.0f}
    },
    {
        {13621.313477f, 13572.966797f, 124.480095f, 3.734221f},
        {13617.682617f, 13578.358398f, 123.483849f, 0.0f},
        {13614.890625f, 13582.505859f, 123.483849f, 0.0f},
        {13612.097656f, 13586.653320f, 123.483849f, 0.0f},
        {13609.304688f, 13590.800781f, 123.393356f, 0.0f}
    },
    {
        {13605.115234f, 13563.460938f, 124.480095f, 3.392572f},
        {13603.500977f, 13569.756836f, 123.483849f, 0.0f},
        {13602.258789f, 13574.600586f, 123.483849f, 0.0f},
        {13601.017578f, 13579.444336f, 123.483849f, 0.0f},
        {13599.775391f, 13584.287109f, 123.296410f, 0.0f}
    }
};

namespace
{
uint8 NextCirclePoint(uint8 point)
{
    return point < 17 ? point + 1 : 0;
}

void SummonAddAt(Creature* summoner, uint32 entry, Position const& pos, float offsetY)
{
    Position spawn(pos.GetPositionX(), pos.GetPositionY() + offsetY, pos.GetPositionZ() + 1.0f, pos.GetOrientation());
    summoner->SummonCreature(entry, spawn, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
}

void SummonFragmentsAt(Creature* summoner, Position const& pos, uint8 count)
{
    for (uint8 i = 0; i < count; ++i)
    {
        Position spawn(pos.GetPositionX() + frand(-2.0f, 2.0f), pos.GetPositionY() + frand(-2.0f, 2.0f), pos.GetPositionZ() + 1.0f, pos.GetOrientation());
        summoner->SummonCreature(NPC_CORRUPTED_FRAGMENT, spawn, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
    }
}

// Shared opener of every trash wave summoned by Hagara
void TrashEngage(ScriptedAI* ai, Creature* me)
{
    me->SetReactState(REACT_AGGRESSIVE);
    ai->DoZoneInCombat();
    if (Unit* target = ai->SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
        ai->AttackStart(target);
}
}

// 55689 - Hagara the Stormbinder
struct boss_hagara_the_stormbinder : public BossAI
{
    boss_hagara_the_stormbinder(Creature* creature) : BossAI(creature, BOSS_HAGARA_THE_STORMBINDER), _trashEvent(false), _specialPhase(false),
        _phase(0), _summonCount(0), _crystalCount(0)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        DespawnIceWaves();

        _trashEvent = false;
        _specialPhase = false;
        _phase = 0;
        _summonCount = 0;
        _crystalCount = 0;

        if (instance->GetData(DATA_HAGARA_EVENT) != DONE)
        {
            // Hagara waits behind the Focusing Iris until her guards are dead
            me->SetVisible(false);
            me->SetUninteractible(true);
            me->SetReactState(REACT_PASSIVE);
            if (!me->FindNearestGameObject(GO_THE_FOCUSING_IRIS, 100.0f))
                me->SummonGameObject(GO_THE_FOCUSING_IRIS, HagaraCenterPos, QuaternionData(0.0f, 0.0f, 0.0f, 1.0f), 7_days);
        }
        else
        {
            me->SetVisible(true);
            me->SetUninteractible(false);
            me->SetReactState(REACT_DEFENSIVE);
        }

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WATERY_ENTRENCHMENT);
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);

        events.ScheduleEvent(EVENT_BERSERK, 8min);
        if (urand(0, 1))
        {
            events.ScheduleEvent(EVENT_FROZEN_TEMPEST_1, 32s);
            DoCastSelf(SPELL_HAGARA_FROST_AXES, true);
        }
        else
        {
            events.ScheduleEvent(EVENT_ELECTRICAL_STORM_1, 32s);
            DoCastSelf(SPELL_HAGARA_LIGHTNING_AXES, true);
        }
        events.ScheduleEvent(EVENT_SHATTERED_ICE, 10500ms, 15s);
        events.ScheduleEvent(EVENT_FOCUSED_ASSAULT, 11s);
        events.ScheduleEvent(EVENT_ICE_LANCE, 10s);
        events.ScheduleEvent(EVENT_ICY_TOMB, 20s);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        if (me->IsInCombat())
            DoZoneInCombat(summon);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_START_EVENT && !_trashEvent && instance->GetData(DATA_HAGARA_EVENT) != DONE)
        {
            _trashEvent = true;
            events.ScheduleEvent(EVENT_CHECK_PLAYERS, 1s);
            events.ScheduleEvent(EVENT_TRASH_WAVE_1, 10s);
        }
        else if (action == ACTION_CRYSTAL_DIED && _crystalCount > 0)
        {
            if (--_crystalCount == 0)
                SpecialPhaseEnd();
        }
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_PHASE ? _phase : 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        DespawnIceWaves();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WATERY_ENTRENCHMENT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ICY_TOMB);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FROSTFLAKE);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (!_trashEvent || _phase == 0 || _phase > 5)
            return;

        switch (summon->GetEntry())
        {
            case NPC_STORMBORN_MYRMIDON:
            case NPC_STORMBINDER_ADEPT:
            case NPC_TWILIGHT_FROST_EVOKER:
            case NPC_CORRUPTED_FRAGMENT:
            case NPC_LIEUTENANT_SHARA:
                break;
            default:
                return;
        }

        if (_summonCount > 1)
        {
            --_summonCount;
            return;
        }

        _summonCount = 0;
        summons.DespawnEntry(NPC_HAGARA_TRASH_TWILIGHT_PORTAL);
        switch (_phase)
        {
            case 1: events.ScheduleEvent(EVENT_TRASH_WAVE_2, 3s); break;
            case 2: events.ScheduleEvent(EVENT_TRASH_WAVE_3, 3s); break;
            case 3: events.ScheduleEvent(EVENT_TRASH_WAVE_4, 3s); break;
            case 4: events.ScheduleEvent(EVENT_TRASH_WAVE_5, 3s); break;
            case 5: events.ScheduleEvent(EVENT_TRASH_DONE, 3s); break;
            default: break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_trashEvent && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING) && !_specialPhase)
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_CHECK_PLAYERS:
                    // the guards give up when the raid leaves the platform
                    if (!me->SelectNearestPlayer(60.0f))
                    {
                        events.Reset();
                        Reset();
                        return;
                    }
                    events.Repeat(1s);
                    break;
                case EVENT_TRASH_WAVE_1:
                    me->SummonCreature(NPC_HAGARA_TRASH_TWILIGHT_PORTAL, HagaraPortalPos[1]);
                    events.ScheduleEvent(EVENT_TRASH_WAVE_1_ADDS, 3s);
                    break;
                case EVENT_TRASH_WAVE_1_ADDS:
                    _phase = 1;
                    _summonCount = 4;
                    SummonAddAt(me, NPC_TWILIGHT_FROST_EVOKER, HagaraPortalPos[1], 4.0f);
                    SummonAddAt(me, NPC_STORMBORN_MYRMIDON, HagaraPortalPos[1], 2.0f);
                    SummonAddAt(me, NPC_STORMBORN_MYRMIDON, HagaraPortalPos[1], -2.0f);
                    SummonAddAt(me, NPC_TWILIGHT_FROST_EVOKER, HagaraPortalPos[1], -4.0f);
                    break;
                case EVENT_TRASH_WAVE_2:
                    _phase = 2;
                    _summonCount = 12;
                    for (uint8 side : { 0, 2 })
                    {
                        me->SummonCreature(NPC_HAGARA_TRASH_TWILIGHT_PORTAL, HagaraPortalPos[side]);
                        SummonAddAt(me, NPC_STORMBINDER_ADEPT, HagaraPortalPos[side], 0.0f);
                        SummonFragmentsAt(me, HagaraPortalPos[side], 5);
                    }
                    break;
                case EVENT_TRASH_WAVE_3:
                    _phase = 3;
                    _summonCount = 6;
                    for (uint8 side : { 0, 2 })
                    {
                        float sign = side == 0 ? 1.0f : -1.0f;
                        me->SummonCreature(NPC_HAGARA_TRASH_TWILIGHT_PORTAL, HagaraPortalPos[side]);
                        SummonAddAt(me, NPC_STORMBINDER_ADEPT, HagaraPortalPos[side], 0.0f);
                        SummonAddAt(me, NPC_TWILIGHT_FROST_EVOKER, HagaraPortalPos[side], 4.0f * sign);
                        SummonAddAt(me, NPC_STORMBORN_MYRMIDON, HagaraPortalPos[side], 2.0f * sign);
                    }
                    break;
                case EVENT_TRASH_WAVE_4:
                    _phase = 4;
                    _summonCount = 10;
                    me->SummonCreature(NPC_HAGARA_TRASH_TWILIGHT_PORTAL, HagaraPortalPos[1]);
                    SummonFragmentsAt(me, HagaraPortalPos[1], 10);
                    break;
                case EVENT_TRASH_WAVE_5:
                    _phase = 5;
                    _summonCount = 1;
                    SummonAddAt(me, NPC_LIEUTENANT_SHARA, HagaraPortalPos[1], 0.0f);
                    break;
                case EVENT_TRASH_DONE:
                    _phase = 0;
                    _trashEvent = false;
                    instance->SetData(DATA_HAGARA_EVENT, DONE);
                    events.CancelEvent(EVENT_CHECK_PLAYERS);
                    me->SetVisible(true);
                    me->SetUninteractible(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                        AttackStart(target);
                    else if (Player* player = me->SelectNearestPlayer(150.0f))
                        AttackStart(player);
                    break;
                case EVENT_SHATTERED_ICE:
                {
                    Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true);
                    if (!target)
                        target = me->GetVictim();
                    if (target)
                        DoCast(target, SPELL_SHATTERED_ICE);
                    events.Repeat(10500ms);
                    break;
                }
                case EVENT_FOCUSED_ASSAULT:
                    DoCastVictim(SPELL_FOCUSED_ASSAULT);
                    events.Repeat(15s);
                    break;
                case EVENT_ICY_TOMB:
                    DoCastAOE(SPELL_ICY_TOMB_AOE, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, RAID_MODE(2, 5, 2, 6)));
                    break;
                case EVENT_ICE_LANCE:
                {
                    std::list<Unit*> targets;
                    SelectTargetList(targets, 3, SelectTargetMethod::MinDistance, 0, 0.0f, true);
                    uint8 i = 0;
                    for (Unit* target : targets)
                    {
                        if (Creature* lance = me->SummonCreature(NPC_ICE_LANCE, HagaraIceLancePos[i++], TEMPSUMMON_TIMED_DESPAWN, 15s))
                            lance->AI()->SetGUID(target->GetGUID(), DATA_ICE_LANCE_GUID);
                        if (i >= 3)
                            break;
                    }
                    break;
                }
                case EVENT_FROZEN_TEMPEST_1:
                case EVENT_ELECTRICAL_STORM_1:
                    events.CancelEvent(EVENT_SHATTERED_ICE);
                    events.CancelEvent(EVENT_ICY_TOMB);
                    events.CancelEvent(EVENT_ICE_LANCE);
                    events.CancelEvent(EVENT_FOCUSED_ASSAULT);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->NearTeleportTo(HagaraCenterPos);
                    events.ScheduleEvent(eventId == EVENT_FROZEN_TEMPEST_1 ? EVENT_FROZEN_TEMPEST_2 : EVENT_ELECTRICAL_STORM_2, 1500ms);
                    break;
                case EVENT_FROZEN_TEMPEST_2:
                    _specialPhase = true;
                    _crystalCount = 4;
                    _phase = PHASE_FROST;
                    for (Position const& pos : HagaraFrozenCrystalPos)
                        if (Creature* crystal = me->SummonCreature(NPC_FROZEN_BINDING_CRYSTAL, pos))
                            crystal->CastSpell(me, SPELL_CRYSTALLINE_TETHER_1);
                    DoCastSelf(SPELL_FROZEN_TEMPEST);
                    events.ScheduleEvent(EVENT_ICE_WAVE, 6s);
                    events.ScheduleEvent(EVENT_ICICLE, 2s);
                    events.ScheduleEvent(EVENT_WATERY_ENTRENCHMENT, 7s);
                    events.ScheduleEvent(EVENT_END_SPECIAL_PHASE, 305s);
                    if (IsHeroic())
                        events.ScheduleEvent(EVENT_FROSTFLAKE, 2s, 5s);
                    break;
                case EVENT_WATERY_ENTRENCHMENT:
                    // the water pool covers the inner ring of the platform
                    for (MapReference const& ref : me->GetMap()->GetPlayers())
                    {
                        Player* player = ref.GetSource();
                        if (!player || !player->IsAlive())
                            continue;
                        if (me->GetDistance(player) <= 23.0f)
                        {
                            if (!player->HasAura(SPELL_WATERY_ENTRENCHMENT))
                                player->CastSpell(player, SPELL_WATERY_ENTRENCHMENT, true);
                        }
                        else
                            player->RemoveAurasDueToSpell(SPELL_WATERY_ENTRENCHMENT);
                    }
                    events.Repeat(1s);
                    break;
                case EVENT_ICE_WAVE:
                    for (uint8 point : { 0, 5, 9, 14 })
                    {
                        if (Creature* wave = me->SummonCreature(NPC_ICE_WAVE, me->GetPosition()))
                        {
                            wave->AI()->SetData(DATA_CIRCLE_POINT, point);
                            wave->AI()->SetData(DATA_MAIN_WAVE, 1);
                            wave->GetMotionMaster()->MovePoint(POINT_ICE_WAVE, HagaraCirclePos[point][0]);
                        }
                    }
                    events.ScheduleEvent(EVENT_ICE_WAVE_MOVE, 12s);
                    break;
                case EVENT_ICE_WAVE_MOVE:
                {
                    EntryCheckPredicate pred(NPC_ICE_WAVE);
                    summons.DoAction(ACTION_ICE_WAVE_MOVE, pred);
                    break;
                }
                case EVENT_ICICLE:
                {
                    std::list<Unit*> targets;
                    SelectTargetList(targets, RAID_MODE<uint32>(3, 7), SelectTargetMethod::Random, 0, 0.0f, true);
                    for (Unit* target : targets)
                        DoCast(target, SPELL_ICICLE, true);
                    events.Repeat(8s, 9s);
                    break;
                }
                case EVENT_FROSTFLAKE:
                    DoCastAOE(SPELL_FROSTFLAKE, true);
                    events.Repeat(9s, 12s);
                    break;
                case EVENT_ELECTRICAL_STORM_2:
                {
                    _specialPhase = true;
                    _phase = PHASE_LIGHTNING;
                    // four conductors, eight on heroic
                    _crystalCount = IsHeroic() ? 8 : 4;
                    for (uint8 i = 0; i < _crystalCount; ++i)
                        if (Creature* conductor = me->SummonCreature(NPC_CRYSTAL_CONDUCTOR, HagaraConductorPos[i]))
                            conductor->CastSpell(me, SPELL_CRYSTALLINE_TETHER_2);
                    me->SummonCreature(NPC_BOUND_LIGHTNING_ELEMENTAL, HagaraCirclePos[0][3]);
                    DoCastSelf(SPELL_WATER_SHIELD);
                    events.ScheduleEvent(EVENT_LIGHTNING_CONDUIT, 1s);
                    events.ScheduleEvent(EVENT_END_SPECIAL_PHASE, 305s);
                    if (IsHeroic())
                        events.ScheduleEvent(EVENT_STORM_PILLARS, 5s);
                    break;
                }
                case EVENT_STORM_PILLARS:
                    DoCastAOE(SPELL_STORM_PILLARS, true);
                    events.Repeat(5s, 10s);
                    break;
                case EVENT_LIGHTNING_CONDUIT:
                    SpreadLightningConduit();
                    events.Repeat(1s);
                    break;
                case EVENT_END_SPECIAL_PHASE:
                    _crystalCount = 0;
                    SpecialPhaseEnd();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING) && !_specialPhase)
                return;
        }
    }

private:
    void SpecialPhaseEnd()
    {
        _specialPhase = false;
        events.CancelEvent(EVENT_ICICLE);
        events.CancelEvent(EVENT_WATERY_ENTRENCHMENT);
        events.CancelEvent(EVENT_STORM_PILLARS);
        events.CancelEvent(EVENT_LIGHTNING_CONDUIT);
        events.CancelEvent(EVENT_FROSTFLAKE);
        events.CancelEvent(EVENT_END_SPECIAL_PHASE);
        events.CancelEvent(EVENT_ICE_WAVE);
        events.CancelEvent(EVENT_ICE_WAVE_MOVE);

        me->RemoveAurasDueToSpell(SPELL_WATER_SHIELD);
        me->RemoveAurasDueToSpell(SPELL_FROZEN_TEMPEST);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WATERY_ENTRENCHMENT);

        DespawnIceWaves();
        summons.DespawnEntry(NPC_CRYSTAL_CONDUCTOR);
        summons.DespawnEntry(NPC_BOUND_LIGHTNING_ELEMENTAL);
        summons.DespawnEntry(NPC_FROZEN_BINDING_CRYSTAL);

        me->SetReactState(REACT_AGGRESSIVE);
        if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true))
            AttackStart(victim);

        DoCastSelf(SPELL_FEEDBACK, true);

        events.ScheduleEvent(EVENT_ICE_LANCE, 12s);
        events.ScheduleEvent(EVENT_ICY_TOMB, 20s);
        events.ScheduleEvent(EVENT_FOCUSED_ASSAULT, 15s);
        events.ScheduleEvent(EVENT_SHATTERED_ICE, 20s, 30500ms);

        // the two special phases alternate
        if (_phase == PHASE_LIGHTNING)
        {
            events.ScheduleEvent(EVENT_FROZEN_TEMPEST_1, 62s);
            me->RemoveAurasDueToSpell(SPELL_HAGARA_LIGHTNING_AXES);
            DoCastSelf(SPELL_HAGARA_FROST_AXES, true);
        }
        else if (_phase == PHASE_FROST)
        {
            events.ScheduleEvent(EVENT_ELECTRICAL_STORM_1, 62s);
            me->RemoveAurasDueToSpell(SPELL_HAGARA_FROST_AXES);
            DoCastSelf(SPELL_HAGARA_LIGHTNING_AXES, true);
        }
        _phase = 0;
    }

    // 105367 has no periodic effect in 7.3.5 data, so the chain is driven from here:
    // a charged player charges every uncharged player and conductor within 10 yards
    void SpreadLightningConduit()
    {
        std::vector<Player*> charged;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && player->HasAura(SPELL_LIGHTNING_CONDUIT_DUMMY_1))
                    charged.push_back(player);

        for (Player* source : charged)
        {
            for (MapReference const& ref : me->GetMap()->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player || player == source || !player->IsAlive() || player->HasAura(SPELL_LIGHTNING_CONDUIT_DUMMY_1)
                    || !source->IsWithinDistInMap(player, 10.0f))
                    continue;

                source->CastSpell(player, SPELL_LIGHTNING_CONDUIT_DUMMY_1, true);
                source->CastSpell(player, SPELL_LIGHTNING_CONDUIT_DMG, true);
            }

            if (Creature* conductor = source->FindNearestCreature(NPC_CRYSTAL_CONDUCTOR, 10.0f))
            {
                if (conductor->IsAIEnabled() && !conductor->HasAura(SPELL_LIGHTNING_ROD_2))
                {
                    source->CastSpell(conductor, SPELL_LIGHTNING_CONDUIT_DUMMY_1, true);
                    conductor->CastSpell(source, SPELL_LIGHTNING_CONDUIT_DMG, true);
                }
            }
        }
    }

    // ice waves spawn further waves themselves, so they are not all in the summon list
    void DespawnIceWaves()
    {
        std::list<Creature*> waves;
        me->GetCreatureListWithEntryInGrid(waves, NPC_ICE_WAVE, 200.0f);
        for (Creature* wave : waves)
            wave->DespawnOrUnsummon();
    }

    bool _trashEvent;
    bool _specialPhase;
    uint8 _phase;
    uint8 _summonCount;
    uint8 _crystalCount;
};

// 57817 - Stormborn Myrmidon
struct npc_hagara_the_stormbinder_stormborn_myrmidon : public ScriptedAI
{
    npc_hagara_the_stormbinder_stormborn_myrmidon(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        TrashEngage(this, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPARK, 3s, 10s);
        _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 2s, 10s);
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
                case EVENT_SPARK:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_SPARK);
                    _events.Repeat(7s, 9s);
                    break;
                case EVENT_CHAIN_LIGHTNING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_CHAIN_LIGHTNING);
                    _events.Repeat(5s, 7s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 57823 - Stormbinder Adept
struct npc_hagara_the_stormbinder_stormbinder_adept : public ScriptedAI
{
    npc_hagara_the_stormbinder_stormbinder_adept(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        TrashEngage(this, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_TORNADO, 5s, 15s);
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
        _summons.DespawnAll();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_TORNADO)
        {
            DoCastSelf(SPELL_TORNADO);
            _events.Repeat(15s, 20s);
        }
    }

private:
    EventMap _events;
    SummonList _summons;
};

// 57921 - Tornado Stalker
struct npc_hagara_the_stormbinder_tornado_stalker : public ScriptedAI
{
    npc_hagara_the_stormbinder_tornado_stalker(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_TORNADO_VISUAL, true);
        DoCastSelf(SPELL_TORNADO_AURA, true);
        _events.ScheduleEvent(EVENT_TORNADO, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_TORNADO)
        {
            if (Player* target = me->SelectNearestPlayer(100.0f))
            {
                DoCast(target, SPELL_TORNADO_FIXATE, true);
                me->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f);
            }
        }
    }

private:
    EventMap _events;
};

// 57807 - Twilight Frost Evoker
struct npc_hagara_the_stormbinder_twilight_frost_evoker : public ScriptedAI
{
    npc_hagara_the_stormbinder_twilight_frost_evoker(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        TrashEngage(this, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FROST_BOLT, 1ms);
        _events.ScheduleEvent(EVENT_BLIZZARD, 5s, 15s);
        _events.ScheduleEvent(EVENT_SHACKLES_OF_ICE, 5s, 15s);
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
                case EVENT_FROST_BOLT:
                    DoCastVictim(SPELL_FROST_BOLT);
                    _events.Repeat(1600ms);
                    break;
                case EVENT_BLIZZARD:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 20.0f, true))
                        DoCast(target, SPELL_BLIZZARD);
                    _events.Repeat(16s, 20s);
                    break;
                case EVENT_SHACKLES_OF_ICE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 20.0f, true))
                        DoCast(target, SPELL_SHACKLES_OF_ICE);
                    _events.Repeat(8s, 14s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 57821 - Lieutenant Shara
struct npc_hagara_the_stormbinder_lieutenant_shara : public ScriptedAI
{
    npc_hagara_the_stormbinder_lieutenant_shara(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        TrashEngage(this, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHATTER, 4s, 6s);
        _events.ScheduleEvent(EVENT_FROST_CORRUPTION, 3s, 10s);
        _events.ScheduleEvent(EVENT_FROZEN_GRASP, 5s, 10s);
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
        _summons.DespawnAll();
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
                case EVENT_SHATTER:
                    DoCastVictim(SPELL_SHATTER);
                    _events.Repeat(8s, 13s);
                    break;
                case EVENT_FROST_CORRUPTION:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_FROST_CORRUPTION);
                    _events.Repeat(10s, 15s);
                    break;
                case EVENT_FROZEN_GRASP:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 0.0f, true))
                        DoCast(target, SPELL_FROZEN_GRASP);
                    _events.Repeat(31s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    SummonList _summons;
};

// 57819 - Corrupted Fragment
struct npc_hagara_the_stormbinder_corrupted_fragment : public ScriptedAI
{
    npc_hagara_the_stormbinder_corrupted_fragment(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        TrashEngage(this, me);
    }
};

// 55695 - Icy Tomb
struct npc_hagara_the_stormbinder_icy_tomb : public ScriptedAI
{
    npc_hagara_the_stormbinder_icy_tomb(Creature* creature) : ScriptedAI(creature), _checkTimer(1000)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type == DATA_TRAPPED_PLAYER)
        {
            _trappedPlayer = guid;
            _checkTimer = 1000;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        ReleasePlayer();
        me->DespawnOrUnsummon(800ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_trappedPlayer.IsEmpty())
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 1000;

        Player* player = ObjectAccessor::GetPlayer(*me, _trappedPlayer);
        if (!player || !player->IsAlive() || !player->HasAura(SPELL_ICY_TOMB))
        {
            ReleasePlayer();
            me->DespawnOrUnsummon();
        }
    }

private:
    void ReleasePlayer()
    {
        if (Player* player = ObjectAccessor::GetPlayer(*me, _trappedPlayer))
            player->RemoveAurasDueToSpell(SPELL_ICY_TOMB);
        _trappedPlayer.Clear();
    }

    ObjectGuid _trappedPlayer;
    uint32 _checkTimer;
};

// 56108 - Ice Lance
struct npc_hagara_the_stormbinder_ice_lance : public ScriptedAI
{
    npc_hagara_the_stormbinder_ice_lance(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        DoCastSelf(SPELL_ICE_LANCE_DUMMY, true);
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != DATA_ICE_LANCE_GUID)
            return;

        _targetPlayer = guid;
        if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
            DoCast(player, SPELL_TARGET);
        else
            me->DespawnOrUnsummon();
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        return type == DATA_ICE_LANCE_GUID ? _targetPlayer : ObjectGuid::Empty;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    ObjectGuid _targetPlayer;
};

// 57867 - Collapsing Icicle
struct npc_hagara_the_stormbinder_collapsing_icicle : public ScriptedAI
{
    npc_hagara_the_stormbinder_collapsing_icicle(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_ICICLE, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_ICICLE)
        {
            DoCastSelf(SPELL_ICICLE_AURA);
            DoCastSelf(SPELL_ICICLE_FALL);
        }
    }

private:
    EventMap _events;
};

// 56104 - Ice Wave
struct npc_hagara_the_stormbinder_ice_wave : public ScriptedAI
{
    npc_hagara_the_stormbinder_ice_wave(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _circlePoint(0),
        _main(false), _despawn(false)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_ICE_WAVE, true);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_CIRCLE_POINT)
            _circlePoint = uint8(data % 18);
        else if (type == DATA_MAIN_WAVE)
            _main = data != 0;
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_ICE_WAVE_MOVE)
        {
            _circlePoint = NextCirclePoint(_circlePoint);
            me->GetMotionMaster()->MovePoint(POINT_ICE_WAVE_MOVE, HagaraCirclePos[_circlePoint][0]);
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (_despawn || type != POINT_MOTION_TYPE || pointId != POINT_ICE_WAVE_MOVE)
            return;

        // the leading wave of a spoke spawns the next segment of the ring, the trailing ones vanish
        if (_main)
        {
            _circlePoint = NextCirclePoint(_circlePoint);
            uint8 next = NextCirclePoint(_circlePoint);
            for (uint8 i = 0; i < 4; ++i)
            {
                if (Creature* wave = me->SummonCreature(NPC_ICE_WAVE, HagaraCirclePos[_circlePoint][i]))
                {
                    wave->SetSpeedRate(MOVE_RUN, 0.8f - 0.1f * i);
                    wave->AI()->SetData(DATA_CIRCLE_POINT, _circlePoint);
                    wave->AI()->SetData(DATA_MAIN_WAVE, i == 0 ? 1 : 0);
                    wave->GetMotionMaster()->MovePoint(POINT_ICE_WAVE_MOVE, HagaraCirclePos[next][i]);
                }
            }
        }
        _despawn = true;
        me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_despawn)
            return;

        if (!_instance || _instance->GetBossState(BOSS_HAGARA_THE_STORMBINDER) != IN_PROGRESS)
        {
            _despawn = true;
            me->DespawnOrUnsummon(100ms);
        }
    }

private:
    InstanceScript* _instance;
    uint8 _circlePoint;
    bool _main;
    bool _despawn;
};

// 56136 - Frozen Binding Crystal
struct npc_hagara_the_stormbinder_frozen_binding_crystal : public ScriptedAI
{
    npc_hagara_the_stormbinder_frozen_binding_crystal(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_CRYSTALLINE_OVERLOAD_1);

        if (Creature* hagara = _instance ? _instance->GetCreature(BOSS_HAGARA_THE_STORMBINDER) : nullptr)
        {
            hagara->RemoveAurasDueToSpell(SPELL_CRYSTALLINE_TETHER_1, me->GetGUID());
            hagara->AI()->DoAction(ACTION_CRYSTAL_DIED);
        }

        me->DespawnOrUnsummon(2s);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

// 56165 - Crystal Conductor
struct npc_hagara_the_stormbinder_crystal_conductor : public ScriptedAI
{
    npc_hagara_the_stormbinder_crystal_conductor(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _overloaded(false)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (_overloaded || (spellInfo->Id != SPELL_OVERLOAD_2 && spellInfo->Id != SPELL_LIGHTNING_CONDUIT_DUMMY_1))
            return;

        _overloaded = true;
        DoCastSelf(SPELL_LIGHTNING_ROD_2, true);
        _events.ScheduleEvent(EVENT_CHECK_PLAYERS, 2s);

        if (Creature* hagara = _instance ? _instance->GetCreature(BOSS_HAGARA_THE_STORMBINDER) : nullptr)
        {
            hagara->RemoveAurasDueToSpell(SPELL_CRYSTALLINE_TETHER_2, me->GetGUID());
            hagara->AI()->DoAction(ACTION_CRYSTAL_DIED);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CHECK_PLAYERS)
        {
            // an overloaded conductor charges whoever stands next to it
            if (Player* player = me->SelectNearestPlayer(10.0f))
                DoCast(player, SPELL_LIGHTNING_CONDUIT_DUMMY_1, true);
            _events.Repeat(1s);
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _overloaded;
};

// 56700 - Bound Lightning Elemental
struct npc_hagara_the_stormbinder_bound_lightning_elemental : public ScriptedAI
{
    npc_hagara_the_stormbinder_bound_lightning_elemental(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_CHECK_PLAYERS, 2s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // its death overloads the nearest conductor
        if (Creature* conductor = me->FindNearestCreature(NPC_CRYSTAL_CONDUCTOR, 100.0f))
            DoCast(conductor, SPELL_OVERLOAD_2, true);
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CHECK_PLAYERS)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            DoZoneInCombat();
        }

        if (!UpdateVictim())
            return;
    }

private:
    EventMap _events;
};

// 210132 - The Focusing Iris
struct go_hagara_the_stormbinder_the_focusing_iris : public GameObjectAI
{
    go_hagara_the_stormbinder_the_focusing_iris(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        if (!_instance)
            return true;

        if (_instance->GetBossState(BOSS_WARLORD_ZONOZZ) != DONE || _instance->GetBossState(BOSS_YORSAHJ_THE_UNSLEEPING) != DONE)
        {
            DSTeleportAllPlayers(me->GetMap(), DSTeleportPos[0]);
            return true;
        }

        if (Creature* hagara = _instance->GetCreature(BOSS_HAGARA_THE_STORMBINDER))
        {
            hagara->AI()->DoAction(ACTION_START_EVENT);
            me->DespawnOrUnsummon();
        }
        return true;
    }

private:
    InstanceScript* _instance;
};

// 109317 - Frozen Grasp
class spell_hagara_the_stormbinder_frozen_grasp : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetCaster(), SPELL_FROZEN_GRASP_GRIP, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hagara_the_stormbinder_frozen_grasp::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 104448 - Icy Tomb
class spell_hagara_the_stormbinder_icy_tomb_aoe : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // the tank is never entombed
        if (targets.size() > 1)
            if (Unit* victim = GetCaster()->GetVictim())
                targets.remove(victim);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ICY_TOMB_DUMMY, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hagara_the_stormbinder_icy_tomb_aoe::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_hagara_the_stormbinder_icy_tomb_aoe::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 104449 - Icy Tomb
class spell_hagara_the_stormbinder_icy_tomb_dummy : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ICY_TOMB, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hagara_the_stormbinder_icy_tomb_dummy::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 104451 - Icy Tomb
class spell_hagara_the_stormbinder_icy_tomb : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (TempSummon* tomb = caster->SummonCreature(NPC_ICY_TOMB, GetTarget()->GetPosition()))
            tomb->AI()->SetGUID(GetTarget()->GetGUID(), DATA_TRAPPED_PLAYER);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_hagara_the_stormbinder_icy_tomb::OnApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 105287 - Ice Lance
class spell_hagara_the_stormbinder_ice_lance_target : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // the first player standing between the lance and its target soaks the hit
        Creature* lance = GetCaster()->ToCreature();
        Player* player = lance ? ObjectAccessor::GetPlayer(*lance, lance->AI()->GetGUID(DATA_ICE_LANCE_GUID)) : nullptr;
        if (!player)
        {
            targets.clear();
            return;
        }

        WorldObject* soaker = nullptr;
        for (WorldObject* target : targets)
            if (target->IsInBetween(lance, player, 4.0f))
                if (!soaker || lance->GetDistance(soaker) > lance->GetDistance(target))
                    soaker = target;

        targets.clear();
        targets.push_back(soaker ? soaker : player);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ICE_LANCE_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hagara_the_stormbinder_ice_lance_target::FilterTargets, EFFECT_0,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_hagara_the_stormbinder_ice_lance_target::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 109557 - Storm Pillars
class spell_hagara_the_stormbinder_storm_pillars : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_STORM_PILLAR, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hagara_the_stormbinder_storm_pillars::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 109325 - Frostflake
class spell_hagara_the_stormbinder_frostflake : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        if (GetStackAmount() < 9)
            GetAura()->ModStackAmount(1);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && removeMode != AURA_REMOVE_BY_DEATH && removeMode != AURA_REMOVE_BY_ENEMY_SPELL)
            return;

        // leaves a snare pool behind
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_FROSTFLAKE_SNARE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hagara_the_stormbinder_frostflake::HandlePeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hagara_the_stormbinder_frostflake::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_hagara_the_stormbinder()
{
    RegisterDragonSoulCreatureAI(boss_hagara_the_stormbinder);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_stormborn_myrmidon);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_stormbinder_adept);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_tornado_stalker);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_twilight_frost_evoker);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_lieutenant_shara);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_corrupted_fragment);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_icy_tomb);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_ice_lance);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_collapsing_icicle);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_ice_wave);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_frozen_binding_crystal);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_crystal_conductor);
    RegisterDragonSoulCreatureAI(npc_hagara_the_stormbinder_bound_lightning_elemental);
    RegisterDragonSoulGameObjectAI(go_hagara_the_stormbinder_the_focusing_iris);
    RegisterSpellScript(spell_hagara_the_stormbinder_frozen_grasp);
    RegisterSpellScript(spell_hagara_the_stormbinder_icy_tomb_aoe);
    RegisterSpellScript(spell_hagara_the_stormbinder_icy_tomb_dummy);
    RegisterSpellScript(spell_hagara_the_stormbinder_icy_tomb);
    RegisterSpellScript(spell_hagara_the_stormbinder_ice_lance_target);
    RegisterSpellScript(spell_hagara_the_stormbinder_storm_pillars);
    RegisterSpellScript(spell_hagara_the_stormbinder_frostflake);
}
