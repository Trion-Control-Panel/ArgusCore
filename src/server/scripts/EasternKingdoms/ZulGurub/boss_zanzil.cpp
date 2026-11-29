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

#include "zulgurub.h"
#include "Containers.h"
#include "DynamicObject.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum Yells
{
    // Zanzil
    SAY_AGGRO                           = 0,
    SAY_ANNOUNCE_ZANZIL_ZOMBIES         = 1,
    SAY_ZANZILI_ZOMBIES                 = 2,
    SAY_ANNOUNCE_ZANZILS_GRAVEYARD_GAS  = 3,
    SAY_ZANZILS_GRAVEYARD_GAS           = 4,
    SAY_ANNOUNCE_ZANZILI_BERSEKER       = 5,
    SAY_ZANZILI_BERSEKER                = 6,
    SAY_PLAYER_KILL                     = 7,
    SAY_DEATH                           = 8,

    // Zanzili Berserker (7.3.5 creature_text group order)
    SAY_ANNOUNCE_PURSUIT_PLAYER         = 0,
    SAY_WHISPER_PURSUIT_PLAYER          = 1
};

enum Spells
{
    // Zanzil
    SPELL_ZANZILI_FIRE                          = 96914,
    SPELL_ZANZILI_FIRE_TRIGGERED                = 96916,
    SPELL_TERRIBLE_TONIC                        = 96348,
    SPELL_VOODOO_BOLT                           = 96346,
    SPELL_ZANZILS_RESURRECTION_ELIXIR_BLUE      = 96316,
    SPELL_ZANZILS_RESURRECTION_ELIXIR_TRIGGERED = 96317,
    SPELL_ZANZILS_RESURRECTION_ELIXIR_RED       = 96319,
    SPELL_ZANZILS_GRAVEYARD_GAS                 = 96338,
    SPELL_ZANZILS_GRAVEYARD_GAS_DAMAGE          = 96335,

    // Zanzili Berserker
    SPELL_PURSUIT                               = 96342,
    SPELL_THUNDERCLAP                           = 96340,
    SPELL_KNOCK_AWAY                            = 96341,

    // Zanzil's Toxic Gas
    SPELL_TOXIC_GAS_SOUND                       = 96500,
    SPELL_GREEN_GAS                             = 97180
};

enum Events
{
    // Zanzil
    EVENT_ZANZILI_FIRE = 1,
    EVENT_TERRIBLE_TONIC,
    EVENT_VOODOO_BOLT,
    EVENT_ZANZILS_SECRET_TECHNIQUE,
    EVENT_RESPAWN_ZOMBIE_GROUP,
    EVENT_RESPAWN_BERSERKER,
    EVENT_ZANZILS_GRAVEYARD_GAS_DAMAGE,
    EVENT_END_GRAVEYARD_GAS,

    // Zanzili Berserker
    EVENT_PURSUIT,
    EVENT_THUNDERCLAP,
    EVENT_KNOCK_AWAY
};

enum SecretTechniques
{
    TECHNIQUE_NONE = 0,
    TECHNIQUE_BLUE_RESURRECTION_ELIXIR,
    TECHNIQUE_RED_RESURRECTION_ELIXIR,
    TECHNIQUE_GRAVEYARD_GAS
};

enum Misc
{
    SUMMON_GROUP_ZOMBIES_COUNT      = 4,    // groups 0-3: the four zombie piles
    SUMMON_GROUP_TOXIC_GAS          = 4,
    AI_ANIM_KIT_ZOMBIE_DORMANT      = 1288,
    AI_ANIM_KIT_BERSERKER_DORMANT   = 1293,
    BERSERKER_ELIXIR_HITS_TO_WAKE   = 5
};

Position const ZanziliBerserkerPositions[] =
{
    { -11541.43f, -1298.149f, 85.2326f,  2.338741f },
    { -11544.98f, -1240.557f, 81.50435f, 3.926991f },
    { -11603.58f, -1233.599f, 81.3652f,  5.201081f }
};

Position const ZanziliZombieSpellDestinations[] =
{
    { -11540.43f, -1258.781f, 78.80729f, 0.0f },
    { -11588.05f, -1255.446f, 77.53773f, 0.0f },
    { -11588.19f, -1332.054f, 79.14419f, 0.0f },
    { -11615.35f, -1315.958f, 78.37769f, 0.0f }
};

Position const GreenGasStalkerPos = { -11572.96f, -1272.288f, 77.63614f, 0.0f };

template <std::size_t N>
static uint8 SelectNearestIndex(Position const (&positions)[N], WorldObject const* from)
{
    uint8 nearest = 0;
    for (uint8 i = 1; i < N; ++i)
        if (positions[i].GetExactDist2d(from) < positions[nearest].GetExactDist2d(from))
            nearest = i;
    return nearest;
}

struct boss_zanzil : public BossAI
{
    boss_zanzil(Creature* creature) : BossAI(creature, DATA_ZANZIL), _zombieGroupToRespawn(0), _berserkerToRespawn(0),
        _lastSecretTechnique(TECHNIQUE_NONE) { }

    void Reset() override
    {
        _Reset();
        _zombieGroupToRespawn = 0;
        _berserkerToRespawn = 0;
        _lastSecretTechnique = TECHNIQUE_NONE;
        _reservedTargetGUIDs.clear();
        _toxicGasGUIDs.clear();

        for (uint8 i = 0; i < SUMMON_GROUP_ZOMBIES_COUNT; ++i)
            me->SummonCreatureGroup(i);
        me->SummonCreatureGroup(SUMMON_GROUP_TOXIC_GAS);

        for (Position const& pos : ZanziliBerserkerPositions)
            DoSummon(NPC_ZANZILI_BERSERKER, pos, 4s);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        events.ScheduleEvent(EVENT_ZANZILI_FIRE, 13s, 14s);
        events.ScheduleEvent(EVENT_TERRIBLE_TONIC, 10s, 11s);
        events.ScheduleEvent(EVENT_VOODOO_BOLT, 1ms);
        events.ScheduleEvent(EVENT_ZANZILS_SECRET_TECHNIQUE, 15s, 16s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        EndGraveyardGas();
        _JustDied();
        Talk(SAY_DEATH);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        EndGraveyardGas();
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_PLAYER_KILL);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_ZANZILI_ZOMBIE:
                // Dormant until a red Resurrection Elixir wakes them
                summon->SetReactState(REACT_PASSIVE);
                summon->SetImmuneToPC(true);
                summon->SetUninteractible(true);
                summon->SetAIAnimKitId(AI_ANIM_KIT_ZOMBIE_DORMANT);
                break;
            case NPC_ZANZILI_BERSERKER:
                // Dormant (hanging) until five blue Resurrection Elixir hits wake it
                summon->SetReactState(REACT_PASSIVE);
                summon->SetImmuneToAll(true);
                summon->SetUninteractible(true);
                summon->SetDisableGravity(true);
                summon->SetAIAnimKitId(AI_ANIM_KIT_BERSERKER_DORMANT);
                break;
            case NPC_ZANZILS_TOXIC_GAS:
                _toxicGasGUIDs.push_back(summon->GetGUID());
                break;
            default:
                break;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _reservedTargetGUIDs.push_back(guid);
    }

    GuidVector const& GetAlreadyTargetedObjectGuids() const
    {
        return _reservedTargetGUIDs;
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
                case EVENT_ZANZILI_FIRE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 30.0f, true))
                        DoCast(target, SPELL_ZANZILI_FIRE);
                    events.Repeat(13s, 14s);
                    break;
                case EVENT_TERRIBLE_TONIC:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_TERRIBLE_TONIC);
                    events.Repeat(10s, 11s);
                    break;
                case EVENT_VOODOO_BOLT:
                    DoCastVictim(SPELL_VOODOO_BOLT);
                    events.Repeat(4s, 5s);
                    break;
                case EVENT_ZANZILS_SECRET_TECHNIQUE:
                    DoSecretTechnique();
                    events.Repeat(30s);
                    break;
                case EVENT_RESPAWN_ZOMBIE_GROUP:
                    me->SummonCreatureGroup(_zombieGroupToRespawn);
                    break;
                case EVENT_RESPAWN_BERSERKER:
                    DoSummon(NPC_ZANZILI_BERSERKER, ZanziliBerserkerPositions[_berserkerToRespawn], 4s);
                    break;
                case EVENT_END_GRAVEYARD_GAS:
                    EndGraveyardGas();
                    break;
                case EVENT_ZANZILS_GRAVEYARD_GAS_DAMAGE:
                    instance->DoCastSpellOnPlayers(SPELL_ZANZILS_GRAVEYARD_GAS_DAMAGE);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void DoSecretTechnique()
    {
        me->InterruptNonMeleeSpells(true);
        me->StopMoving();
        events.RescheduleEvent(EVENT_ZANZILI_FIRE, 10s);
        events.RescheduleEvent(EVENT_TERRIBLE_TONIC, 12s);
        events.RescheduleEvent(EVENT_VOODOO_BOLT, 12s + 100ms);

        // Never the same technique twice in a row
        std::vector<SecretTechniques> choices;
        for (SecretTechniques technique : { TECHNIQUE_BLUE_RESURRECTION_ELIXIR, TECHNIQUE_RED_RESURRECTION_ELIXIR, TECHNIQUE_GRAVEYARD_GAS })
            if (technique != _lastSecretTechnique)
                choices.push_back(technique);

        SecretTechniques technique = Trinity::Containers::SelectRandomContainerElement(choices);
        switch (technique)
        {
            case TECHNIQUE_BLUE_RESURRECTION_ELIXIR:
            {
                _berserkerToRespawn = SelectNearestIndex(ZanziliBerserkerPositions, me);
                Position const& dest = ZanziliBerserkerPositions[_berserkerToRespawn];
                Talk(SAY_ANNOUNCE_ZANZILI_BERSEKER);
                Talk(SAY_ZANZILI_BERSEKER);
                me->CastSpell(Position(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ()), SPELL_ZANZILS_RESURRECTION_ELIXIR_BLUE);
                events.ScheduleEvent(EVENT_RESPAWN_BERSERKER, 13s);
                break;
            }
            case TECHNIQUE_RED_RESURRECTION_ELIXIR:
            {
                _reservedTargetGUIDs.clear();
                _zombieGroupToRespawn = SelectNearestIndex(ZanziliZombieSpellDestinations, me);
                Talk(SAY_ANNOUNCE_ZANZIL_ZOMBIES);
                Talk(SAY_ZANZILI_ZOMBIES);
                me->CastSpell(ZanziliZombieSpellDestinations[_zombieGroupToRespawn], SPELL_ZANZILS_RESURRECTION_ELIXIR_RED);
                events.ScheduleEvent(EVENT_RESPAWN_ZOMBIE_GROUP, 13s);
                break;
            }
            case TECHNIQUE_GRAVEYARD_GAS:
                _reservedTargetGUIDs.clear();
                Talk(SAY_ANNOUNCE_ZANZILS_GRAVEYARD_GAS);
                Talk(SAY_ZANZILS_GRAVEYARD_GAS);
                DoCastSelf(SPELL_ZANZILS_GRAVEYARD_GAS);
                events.ScheduleEvent(EVENT_END_GRAVEYARD_GAS, 21s);
                events.ScheduleEvent(EVENT_ZANZILS_GRAVEYARD_GAS_DAMAGE, 9s + 500ms);
                break;
            default:
                break;
        }
        _lastSecretTechnique = technique;
    }

    void EndGraveyardGas()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ZANZILS_GRAVEYARD_GAS_DAMAGE);
        for (ObjectGuid const& guid : _toxicGasGUIDs)
            if (Creature* stalker = ObjectAccessor::GetCreature(*me, guid))
                stalker->RemoveAllAuras();
    }

    uint8 _zombieGroupToRespawn;
    uint8 _berserkerToRespawn;
    SecretTechniques _lastSecretTechnique;
    GuidVector _reservedTargetGUIDs;
    GuidVector _toxicGasGUIDs;
};

struct npc_zanzil_zanzili_berserker : public ScriptedAI
{
    npc_zanzil_zanzili_berserker(Creature* creature) : ScriptedAI(creature), _elixirHits(0) { }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ZANZILS_RESURRECTION_ELIXIR_TRIGGERED)
            return;

        if (++_elixirHits != BERSERKER_ELIXIR_HITS_TO_WAKE)
            return;

        me->SetAIAnimKitId(0);
        me->SetDisableGravity(false);
        me->GetMotionMaster()->MoveFall();
        me->SetUninteractible(false);
        me->SetImmuneToAll(false);
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_PURSUIT, 2s);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_PURSUIT)
            return;

        Unit* victim = target->ToUnit();
        if (!victim)
            return;

        // Pursuit fixates the berserker on its target
        me->GetThreatManager().ResetAllThreat();
        AddThreat(victim, 5000000.0f);
        Talk(SAY_WHISPER_PURSUIT_PLAYER, victim);
        Talk(SAY_ANNOUNCE_PURSUIT_PLAYER, victim);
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
                case EVENT_PURSUIT:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                        DoCast(target, SPELL_PURSUIT);
                    _events.ScheduleEvent(EVENT_THUNDERCLAP, 7s);
                    _events.ScheduleEvent(EVENT_KNOCK_AWAY, 6s);
                    _events.Repeat(14s);
                    break;
                case EVENT_THUNDERCLAP:
                    DoCastAOE(SPELL_THUNDERCLAP);
                    break;
                case EVENT_KNOCK_AWAY:
                    DoCastVictim(SPELL_KNOCK_AWAY);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    uint8 _elixirHits;
};

// 96914 - Zanzili Fire
class spell_zanzil_zanzili_fire : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ZANZILI_FIRE_TRIGGERED });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _applyPosition = GetUnitOwner()->GetPosition();
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (aurEff->GetTickNumber() > 15)
        {
            Remove();
            return;
        }

        // A line of fire moving forward from where Zanzil stood
        Position dest = _applyPosition;
        float distance = aurEff->GetTickNumber() * 2.0f;
        dest.m_positionX += std::cos(_applyPosition.GetOrientation()) * distance;
        dest.m_positionY += std::sin(_applyPosition.GetOrientation()) * distance;
        GetTarget()->CastSpell(dest, SPELL_ZANZILI_FIRE_TRIGGERED, aurEff);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_zanzil_zanzili_fire::AfterApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_zanzil_zanzili_fire::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    Position _applyPosition;
};

// 96316, 96319 - Zanzil's Resurrection Elixir
class spell_zanzil_zanzils_resurrection_elixir : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ZANZILS_RESURRECTION_ELIXIR_BLUE, SPELL_ZANZILS_RESURRECTION_ELIXIR_RED });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // The periodic trigger hits around the elixir puddle, not around Zanzil
        PreventDefaultAction();
        Unit* target = GetTarget();
        DynamicObject* object = target->GetDynObject(GetId());
        if (!object)
            return;

        target->CastSpell(object->GetPosition(), aurEff->GetSpellEffectInfo().TriggerSpell, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_zanzil_zanzils_resurrection_elixir::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class ZanzilReservedGuidCheck
{
    public:
        explicit ZanzilReservedGuidCheck(GuidVector const& reservedGuids) : _reservedGuids(reservedGuids) { }

        bool operator()(WorldObject* target) const
        {
            return std::find(_reservedGuids.begin(), _reservedGuids.end(), target->GetGUID()) != _reservedGuids.end();
        }

    private:
        GuidVector const& _reservedGuids;
};

static void RemoveAlreadyTargeted(Unit* caster, std::list<WorldObject*>& targets, std::size_t maxTargets)
{
    if (targets.empty())
        return;

    // Prefer creatures that were not hit by a previous tick; fall back to the full list
    std::list<WorldObject*> fallback = targets;
    if (Creature* creature = caster->ToCreature())
        if (boss_zanzil* ai = CAST_AI(boss_zanzil, creature->AI()))
            targets.remove_if(ZanzilReservedGuidCheck(ai->GetAlreadyTargetedObjectGuids()));

    if (targets.empty())
        targets = fallback;

    Trinity::Containers::RandomResize(targets, maxTargets);
}

static void ReserveTarget(Unit* caster, WorldObject* target)
{
    if (!target)
        return;

    if (Creature* creature = caster->ToCreature())
        if (creature->IsAIEnabled())
            creature->AI()->SetGUID(target->GetGUID(), 0);
}

// 96470 - Zanzil's Resurrection Elixir
class spell_zanzil_zanzils_resurrection_elixir_red_script : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        RemoveAlreadyTargeted(GetCaster(), targets, 5);
    }

    void HandleGuidReservation(SpellEffIndex /*effIndex*/)
    {
        ReserveTarget(GetCaster(), GetHitCreature());
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Creature* target = GetHitCreature();
        if (!target || target->GetAIAnimKitId() != AI_ANIM_KIT_ZOMBIE_DORMANT)
            return;

        target->SetAIAnimKitId(0);
        target->SetImmuneToPC(false);
        target->SetUninteractible(false);

        if (target->IsAIEnabled())
            target->AI()->DoZoneInCombat();

        target->m_Events.AddEventAtOffset([target]()
        {
            target->SetReactState(REACT_AGGRESSIVE);
        }, 3500ms);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_zanzil_zanzils_resurrection_elixir_red_script::FilterTargets, EFFECT_0,
            TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectLaunchTarget += SpellEffectFn(spell_zanzil_zanzils_resurrection_elixir_red_script::HandleGuidReservation, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_zanzil_zanzils_resurrection_elixir_red_script::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 96339 - Zanzil's Graveyard Gas
class spell_zanzil_zanzils_graveyard_gas : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXIC_GAS_SOUND, SPELL_GREEN_GAS });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        RemoveAlreadyTargeted(GetCaster(), targets, 3);
    }

    void HandleGuidReservation(SpellEffIndex /*effIndex*/)
    {
        ReserveTarget(GetCaster(), GetHitCreature());
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (target->GetDistance(GreenGasStalkerPos) > 1.0f)
            target->CastSpell(target, SPELL_TOXIC_GAS_SOUND, true);
        else
            target->CastSpell(target, SPELL_GREEN_GAS, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_zanzil_zanzils_graveyard_gas::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectLaunchTarget += SpellEffectFn(spell_zanzil_zanzils_graveyard_gas::HandleGuidReservation, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_zanzil_zanzils_graveyard_gas::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 96325 - Frostburn Formula
class spell_zanzil_frostburn_formula : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // The freeze from Zanzil's cauldron never procs on dungeon bosses
        if (Unit* target = eventInfo.GetProcTarget())
            if (Creature* creature = target->ToCreature())
                return !creature->IsDungeonBoss();

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_zanzil_frostburn_formula::CheckProc);
    }
};

void AddSC_boss_zanzil()
{
    RegisterZulGurubCreatureAI(boss_zanzil);
    RegisterZulGurubCreatureAI(npc_zanzil_zanzili_berserker);
    RegisterSpellScript(spell_zanzil_zanzili_fire);
    RegisterSpellScript(spell_zanzil_zanzils_resurrection_elixir);
    RegisterSpellScript(spell_zanzil_zanzils_resurrection_elixir_red_script);
    RegisterSpellScript(spell_zanzil_zanzils_graveyard_gas);
    RegisterSpellScript(spell_zanzil_frostburn_formula);
}
