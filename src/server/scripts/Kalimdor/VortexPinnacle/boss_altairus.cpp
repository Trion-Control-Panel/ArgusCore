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
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "vortex_pinnacle.h"

namespace VortexPinnacle::Altairus
{
enum Spells
{
    // Altairus
    SPELL_CALL_THE_WIND         = 88276,
    SPELL_CHILLING_BREATH       = 88322,
    SPELL_LIGHTNING_BLAST       = 88357,

    // Invisible Stalker
    SPELL_SAFE_AREA             = 88350,
    SPELL_CALL_THE_WIND_CHANNEL = 88772,

    // Air Current
    SPELL_CALL_THE_WIND_AURA    = 88244,
    SPELL_UPWIND_OF_ALTAIRUS    = 88282,
    SPELL_DOWNWIND_OF_ALTAIRUS  = 88286
};

enum Texts
{
    SAY_ANNOUNCE_CALL_THE_WIND      = 0,
    SAY_ANNOUNCE_LIGHTNING_BLAST    = 1
};

enum Events
{
    EVENT_CALL_THE_WIND = 1,
    EVENT_CHILLING_BREATH,
    EVENT_CHANNEL_CALL_THE_WIND
};

enum Data
{
    DATA_AIR_CURRENT = 1
};

constexpr uint8 MaxTwisters = 24;
constexpr uint8 MaxAirCurrents = 4;

Position const InvisibleStalkerPos = { -1216.12f, 64.026f, 734.2573f };

// The four wind directions, only summoned when the database does not spawn the Air Currents
Position const AirCurrentPositions[MaxAirCurrents] =
{
    { -1192.89f, 119.983f, 740.083f, 1.11701f },
    { -1159.61f, 40.6719f, 740.083f, 5.91667f },
    { -1271.69f, 87.2951f, 740.083f, 2.75762f },
    { -1239.14f, 8.40625f, 740.083f, 4.31096f }
};

Position const TwisterSpawnPoints[MaxTwisters] =
{
    { -1226.936f, 58.03993f, 734.2574f },
    { -1250.604f, 78.47916f, 729.8842f },
    { -1255.609f, 63.03125f, 729.05f   },
    { -1235.368f, 85.2691f,  732.747f  },
    { -1245.059f, 61.33333f, 732.6014f },
    { -1237.84f,  72.69965f, 734.2705f },
    { -1190.684f, 69.16666f, 734.2564f },
    { -1194.172f, 54.2066f,  734.2574f },
    { -1215.405f, 65.88541f, 734.2574f },
    { -1236.722f, 48.6632f,  734.2571f },
    { -1193.104f, 82.77431f, 737.7465f },
    { -1210.278f, 80.68056f, 734.2574f },
    { -1202.799f, 68.46702f, 734.2574f },
    { -1224.179f, 76.04688f, 734.2574f },
    { -1244.069f, 92.11979f, 729.0458f },
    { -1211.163f, 53.77778f, 734.2574f },
    { -1198.332f, 106.1181f, 740.7894f },
    { -1203.602f, 93.05209f, 738.5089f },
    { -1242.745f, 37.7257f,  734.257f  },
    { -1219.642f, 93.82291f, 737.8855f },
    { -1223.229f, 40.89063f, 734.2574f },
    { -1211.016f, 105.4375f, 740.8424f },
    { -1189.568f, 95.77604f, 740.8668f },
    { -1204.863f, 40.49826f, 734.2564f }
};

// 43873 - Altairus
struct boss_altairus : public BossAI
{
    boss_altairus(Creature* creature) : BossAI(creature, BOSS_ALTAIRUS) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.ScheduleEvent(EVENT_CALL_THE_WIND, 6s);
        events.ScheduleEvent(EVENT_CHILLING_BREATH, 10s, 14s);

        if (Creature* stalker = me->SummonCreature(NPC_INVISIBLE_STALKER, InvisibleStalkerPos, TEMPSUMMON_MANUAL_DESPAWN))
        {
            stalker->CastSpell(stalker, SPELL_SAFE_AREA);
            _invisibleStalkerGUID = stalker->GetGUID();
        }

        std::list<Creature*> airCurrents;
        me->GetCreatureListWithEntryInGrid(airCurrents, NPC_AIR_CURRENT, 150.0f);
        if (airCurrents.empty())
            for (Position const& pos : AirCurrentPositions)
                me->SummonCreature(NPC_AIR_CURRENT, pos, TEMPSUMMON_MANUAL_DESPAWN);

        if (IsHeroic() || IsTimewalking())
        {
            for (Position const& pos : TwisterSpawnPoints)
            {
                if (Creature* twister = me->SummonCreature(NPC_TWISTER, pos, TEMPSUMMON_MANUAL_DESPAWN))
                {
                    twister->SetHover(true);
                    twister->GetMotionMaster()->MoveRandom(10.0f);
                }
            }
        }
    }

    void JustSummoned(Creature* summon) override
    {
        // Stalkers and wind directions must stay out of combat
        if (summon->GetEntry() == NPC_INVISIBLE_STALKER || summon->GetEntry() == NPC_AIR_CURRENT)
            summons.Summon(summon);
        else
            BossAI::JustSummoned(summon);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ClearAirCurrent();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_UPWIND_OF_ALTAIRUS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DOWNWIND_OF_ALTAIRUS);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ClearAirCurrent();
        _JustDied();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_UPWIND_OF_ALTAIRUS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DOWNWIND_OF_ALTAIRUS);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void SetGUID(ObjectGuid const& guid, int32 data) override
    {
        if (data != DATA_AIR_CURRENT)
            return;

        // The previous wind direction stops blowing
        ClearAirCurrent();
        _airCurrentGUID = guid;

        // The stalker turns towards the new wind direction and channels Call the Wind at it
        if (Creature* stalker = ObjectAccessor::GetCreature(*me, _invisibleStalkerGUID))
        {
            if (Creature* airCurrent = ObjectAccessor::GetCreature(*me, guid))
            {
                stalker->InterruptNonMeleeSpells(false);
                stalker->SetFacingToObject(airCurrent);
                events.ScheduleEvent(EVENT_CHANNEL_CALL_THE_WIND, 1200ms);
            }
        }
    }

    ObjectGuid GetGUID(int32 data) const override
    {
        if (data == DATA_AIR_CURRENT)
            return _airCurrentGUID;

        return ObjectGuid::Empty;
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
            switch (eventId)
            {
                case EVENT_CALL_THE_WIND:
                    DoCastAOE(SPELL_CALL_THE_WIND);
                    Talk(SAY_ANNOUNCE_CALL_THE_WIND);
                    events.Repeat(20s, 24s);
                    break;
                case EVENT_CHILLING_BREATH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                        DoCast(target, SPELL_CHILLING_BREATH);
                    events.Repeat(10s, 14s);
                    break;
                case EVENT_CHANNEL_CALL_THE_WIND:
                    if (Creature* stalker = ObjectAccessor::GetCreature(*me, _invisibleStalkerGUID))
                        stalker->CastSpell(stalker, SPELL_CALL_THE_WIND_CHANNEL);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ClearAirCurrent()
    {
        if (Creature* airCurrent = ObjectAccessor::GetCreature(*me, _airCurrentGUID))
            airCurrent->RemoveAurasDueToSpell(SPELL_CALL_THE_WIND_AURA);
        _airCurrentGUID.Clear();
    }

    ObjectGuid _invisibleStalkerGUID;
    ObjectGuid _airCurrentGUID;
};

// 88276 - Call the Wind: picks a new wind direction
class spell_altairus_call_the_wind : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CALL_THE_WIND_AURA });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never the current direction
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->HasAura(SPELL_CALL_THE_WIND_AURA);
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, SPELL_CALL_THE_WIND_AURA, true);

        if (Creature* altairus = GetCaster()->ToCreature())
            if (altairus->IsAIEnabled())
                altairus->AI()->SetGUID(target->GetGUID(), DATA_AIR_CURRENT);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_altairus_call_the_wind::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_altairus_call_the_wind::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 88282 - Upwind of Altairus: players facing along the wind get Downwind instead
class spell_altairus_upwind_of_altairus : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DOWNWIND_OF_ALTAIRUS, SPELL_UPWIND_OF_ALTAIRUS });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        float windOrientation = GetCaster()->GetOrientation();
        targets.remove_if([&](WorldObject const* target)
        {
            if (target->GetTypeId() != TYPEID_PLAYER)
                return true;

            // Normalized difference, so that facings around 0 and 2*pi compare correctly
            float delta = Position::NormalizeOrientation(target->GetOrientation() - windOrientation);
            if (delta > float(M_PI))
                delta = float(2 * M_PI) - delta;

            if (delta <= float(M_PI) / 2)
            {
                _downwindTargetGUIDs.push_back(target->GetGUID());
                return true;
            }

            return false;
        });
    }

    void HandleDownwind()
    {
        for (ObjectGuid const& guid : _downwindTargetGUIDs)
        {
            if (Unit* target = ObjectAccessor::GetUnit(*GetCaster(), guid))
            {
                target->RemoveAurasDueToSpell(SPELL_UPWIND_OF_ALTAIRUS);
                target->CastSpell(target, SPELL_DOWNWIND_OF_ALTAIRUS, true);
            }
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_altairus_upwind_of_altairus::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_altairus_upwind_of_altairus::HandleDownwind);
    }

    std::vector<ObjectGuid> _downwindTargetGUIDs;
};

class spell_altairus_upwind_of_altairus_aura : public AuraScript
{
    void ClearDownwind(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DOWNWIND_OF_ALTAIRUS);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_altairus_upwind_of_altairus_aura::ClearDownwind, EFFECT_0, SPELL_AURA_MELEE_SLOW, AURA_EFFECT_HANDLE_REAL);
    }
};

// 88772 - Call the Wind (stalker channel): targets the current wind direction
class spell_altairus_call_the_wind_channel : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* altairus = instance->GetCreature(BOSS_ALTAIRUS))
            if (altairus->IsAIEnabled())
                if (Creature* airCurrent = ObjectAccessor::GetCreature(*GetCaster(), altairus->AI()->GetGUID(DATA_AIR_CURRENT)))
                    target = airCurrent;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_altairus_call_the_wind_channel::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

// 88322 - Chilling Breath
class spell_altairus_chilling_breath : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_altairus_chilling_breath::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 88350 - Safe Area: leaving the platform around Altairus is punished with Lightning Blast
class spell_altairus_safe_area : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIGHTNING_BLAST });
    }

    void HandleLightningBlast(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->GetTypeId() != TYPEID_PLAYER || !target->IsAlive())
            return;

        InstanceScript* instance = target->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* altairus = instance->GetCreature(BOSS_ALTAIRUS))
        {
            if (!altairus->IsAlive() || !altairus->IsInCombat() || !altairus->IsAIEnabled())
                return;

            altairus->AI()->Talk(SAY_ANNOUNCE_LIGHTNING_BLAST, target);
            altairus->CastSpell(target, SPELL_LIGHTNING_BLAST, true);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_altairus_safe_area::HandleLightningBlast, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};
}

void AddSC_boss_altairus()
{
    using namespace VortexPinnacle::Altairus;
    RegisterVortexPinnacleCreatureAI(boss_altairus);
    RegisterSpellScript(spell_altairus_call_the_wind);
    RegisterSpellAndAuraScriptPair(spell_altairus_upwind_of_altairus, spell_altairus_upwind_of_altairus_aura);
    RegisterSpellScript(spell_altairus_call_the_wind_channel);
    RegisterSpellScript(spell_altairus_chilling_breath);
    RegisterSpellScript(spell_altairus_safe_area);
}
