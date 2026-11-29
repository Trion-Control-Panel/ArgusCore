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
#include "mogu_shan_vault.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum StoneGuardSpells
{
    // Jasper
    SPELL_JASPER_OVERLOAD               = 115843,
    SPELL_JASPER_PETRIFICATION          = 116036,
    SPELL_JASPER_PETRIFICATION_BAR      = 131270,
    SPELL_JASPER_TRUE_FORM              = 115828,
    SPELL_JASPER_CHAINS                 = 130395,
    SPELL_JASPER_CHAINS_VISUAL          = 130403,
    SPELL_JASPER_CHAINS_DAMAGE          = 130404,

    // Jade
    SPELL_JADE_OVERLOAD                 = 115842,
    SPELL_JADE_PETRIFICATION            = 116006,
    SPELL_JADE_PETRIFICATION_BAR        = 131269,
    SPELL_JADE_TRUE_FORM                = 115827,
    SPELL_JADE_SHARDS                   = 116223,

    // Amethyst
    SPELL_AMETHYST_OVERLOAD             = 115844,
    SPELL_AMETHYST_PETRIFICATION        = 116057,
    SPELL_AMETHYST_PETRIFICATION_BAR    = 131255,
    SPELL_AMETHYST_TRUE_FORM            = 115829,
    SPELL_AMETHYST_POOL                 = 116235,   // creates the pool areatrigger
    SPELL_AMETHYST_POOL_DOT             = 130774,

    // Cobalt
    SPELL_COBALT_OVERLOAD               = 115840,
    SPELL_COBALT_PETRIFICATION          = 115852,
    SPELL_COBALT_PETRIFICATION_BAR      = 131268,
    SPELL_COBALT_TRUE_FORM              = 115771,
    SPELL_COBALT_MINE                   = 129460,   // missile, summons 65803

    // Shared
    SPELL_SOLID_STONE                   = 115745,
    SPELL_REND_FLESH                    = 125206,
    SPELL_ANIM_SIT                      = 128886,
    SPELL_ZERO_ENERGY                   = 72242,
    SPELL_FULLY_PETRIFIED               = 115877,
    SPELL_STONE_GUARD_BONUS             = 125144,

    // Energized Tiles (heroic)
    SPELL_TILES_AURA_EFFECT             = 116541,
    SPELL_TILES_DISPLAYED               = 116542,
    SPELL_LIVING_AMETHYST               = 116322,
    SPELL_LIVING_COBALT                 = 116199,
    SPELL_LIVING_JADE                   = 116301,
    SPELL_LIVING_JASPER                 = 116304,

    // Cobalt Mine
    SPELL_COBALT_MINE_VISUAL            = 129455,
    SPELL_COBALT_MINE_EXPLOSION         = 116281
};

enum StoneGuardEvents
{
    // Controller
    EVENT_PETRIFICATION                 = 1,
    EVENT_CRYSTALS,
    EVENT_CHECK_PETRIFICATION,

    // Guardians
    EVENT_CHECK_NEAR_GUARDIANS,
    EVENT_CHECK_ENERGY,
    EVENT_REND_FLESH,
    EVENT_MAIN_ATTACK,
    EVENT_ENRAGE,

    // Tiling creature
    EVENT_TILING,

    // Cobalt mine
    EVENT_MINE_ARMED,
    EVENT_MINE_CHECK
};

enum StoneGuardTexts
{
    SAY_PETRIFICATION                   = 0,    // "%s begins to petrify all players!", one colour per guardian
    SAY_ABOUT_TO_OVERLOAD               = 1
};

enum StoneGuardMisc
{
    // Controller AI SetData id: health percentage of the guardians after a hit (heroic tile power downs)
    SG_DATA_GUARDIAN_HEALTH_PCT         = 1
};

constexpr uint32 SG_PETRIFICATION_STACKS_PER_TICK = 5;
constexpr uint8 SG_PETRIFICATION_MAX_STACKS = 100;
constexpr int32 SG_OVERLOAD_WARNING_ENERGY = 85;
constexpr int32 SG_TRUE_FORM_ENERGY_PER_TICK = 4;     // every 2 seconds, so 2 energy per second
constexpr std::size_t SG_JASPER_CHAINS_PAIRS = 2;

namespace
{
uint32 const StoneGuardEntries[4] = { NPC_JASPER, NPC_JADE, NPC_AMETHYST, NPC_COBALT };

// Where the Living Crystals appear in heroic, same order as StoneGuardEntries
Position const LivingCrystalPos[4] =
{
    { 3919.89f, 1258.59f, 466.363f, 4.66991f },   // Jasper
    { 3878.93f, 1258.49f, 466.363f, 4.69497f },   // Jade
    { 3928.00f, 1246.34f, 466.363f, 4.71147f },   // Amethyst
    { 3870.75f, 1246.28f, 466.363f, 4.54348f }    // Cobalt
};

uint32 const LivingCrystalEntries[4] = { NPC_LIVING_JASPER_CRYSTAL, NPC_LIVING_JADE_CRYSTAL, NPC_LIVING_AMETHYST_CRYSTAL, NPC_LIVING_COBALT_CRYSTAL };

uint32 const LivingCrystalAuras[4] = { SPELL_LIVING_JASPER, SPELL_LIVING_JADE, SPELL_LIVING_AMETHYST, SPELL_LIVING_COBALT };

uint32 const PetrificationSpells[4] = { SPELL_JASPER_PETRIFICATION, SPELL_JADE_PETRIFICATION, SPELL_AMETHYST_PETRIFICATION, SPELL_COBALT_PETRIFICATION };

uint32 const PetrificationBarSpells[4] =
{
    SPELL_JASPER_PETRIFICATION_BAR, SPELL_JADE_PETRIFICATION_BAR, SPELL_AMETHYST_PETRIFICATION_BAR, SPELL_COBALT_PETRIFICATION_BAR
};

struct GuardianSpellSet
{
    uint32 Overload;
    uint32 Petrification;
    uint32 PetrificationBar;
    uint32 TrueForm;
};

GuardianSpellSet GetGuardianSpells(uint32 entry)
{
    switch (entry)
    {
        case NPC_JASPER:
            return { SPELL_JASPER_OVERLOAD, SPELL_JASPER_PETRIFICATION, SPELL_JASPER_PETRIFICATION_BAR, SPELL_JASPER_TRUE_FORM };
        case NPC_JADE:
            return { SPELL_JADE_OVERLOAD, SPELL_JADE_PETRIFICATION, SPELL_JADE_PETRIFICATION_BAR, SPELL_JADE_TRUE_FORM };
        case NPC_AMETHYST:
            return { SPELL_AMETHYST_OVERLOAD, SPELL_AMETHYST_PETRIFICATION, SPELL_AMETHYST_PETRIFICATION_BAR, SPELL_AMETHYST_TRUE_FORM };
        case NPC_COBALT:
            return { SPELL_COBALT_OVERLOAD, SPELL_COBALT_PETRIFICATION, SPELL_COBALT_PETRIFICATION_BAR, SPELL_COBALT_TRUE_FORM };
        default:
            return { 0, 0, 0, 0 };
    }
}

// The guardians the instance knows about and that still exist (one is despawned in 10-player and LFR)
std::vector<Creature*> GetStoneGuardians(WorldObject const* searcher, InstanceScript const* instance, bool aliveOnly)
{
    std::vector<Creature*> guardians;
    if (!instance)
        return guardians;

    for (uint32 entry : StoneGuardEntries)
        if (Creature* guardian = ObjectAccessor::GetCreature(*searcher, instance->GetGuidData(entry)))
            if (!aliveOnly || guardian->IsAlive())
                guardians.push_back(guardian);

    return guardians;
}

Creature* GetStoneGuardController(WorldObject const* searcher, InstanceScript const* instance)
{
    if (!instance)
        return nullptr;

    return ObjectAccessor::GetCreature(*searcher, instance->GetGuidData(NPC_STONE_GUARD_CONTROLER));
}

void RemoveStoneGuardPlayerAuras(InstanceScript* instance)
{
    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FULLY_PETRIFIED);
    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_JASPER_CHAINS);
    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TILES_AURA_EFFECT);
    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_AMETHYST_POOL_DOT);
    for (uint32 spellId : PetrificationBarSpells)
        instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    for (uint32 spellId : LivingCrystalAuras)
        instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
}
}

// 60089 - Stone Guard Controller
struct boss_stone_guard_controller : public ScriptedAI
{
    boss_stone_guard_controller(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature),
        _lastPetrifierEntry(0), _powerDownCount(0), _fightInProgress(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void DoAction(int32 action) override
    {
        if (!_instance)
            return;

        switch (action)
        {
            case ACTION_ENTER_COMBAT:
                StartFight();
                break;
            case ACTION_GUARDIAN_DIED:
                if (_fightInProgress && GetStoneGuardians(me, _instance, true).empty())
                    FinishFight();
                break;
            case ACTION_STOP_PETRIFY:
                // The petrifying guardian overloaded: a new one starts petrifying a few seconds later
                if (_fightInProgress)
                    _events.RescheduleEvent(EVENT_PETRIFICATION, 2s, 5s);
                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != SG_DATA_GUARDIAN_HEALTH_PCT || !_fightInProgress || !IsHeroic())
            return;

        // Heroic: the tiles power down when the guardians fall below 75% and then below 40%
        if ((_powerDownCount == 0 && value < 75) || (_powerDownCount == 1 && value < 40))
        {
            ++_powerDownCount;
            PowerDownTiles();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_fightInProgress || !_instance)
            return;

        // Wipe, evade or all players petrified: the guardians set the encounter to FAIL
        if (_instance->GetBossState(DATA_STONE_GUARD) != IN_PROGRESS)
        {
            CleanUpFight();
            return;
        }

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PETRIFICATION:
                    StartPetrification();
                    // Fallback check; an Overload reschedules it sooner
                    _events.ScheduleEvent(EVENT_PETRIFICATION, 5s);
                    break;
                case EVENT_CRYSTALS:
                    SummonLivingCrystals();
                    break;
                case EVENT_CHECK_PETRIFICATION:
                    if (AreAllPlayersPetrified())
                    {
                        // Fully Petrified players are immune to everything, so the fight could never end otherwise
                        _instance->SetBossState(DATA_STONE_GUARD, FAIL);
                        return;
                    }
                    _events.ScheduleEvent(EVENT_CHECK_PETRIFICATION, 1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartFight()
    {
        _events.Reset();
        _lastPetrifierEntry = 0;
        _powerDownCount = 0;
        _fightInProgress = true;

        for (Creature* guardian : GetStoneGuardians(me, _instance, true))
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, guardian);

        _events.ScheduleEvent(EVENT_PETRIFICATION, 7s);
        _events.ScheduleEvent(EVENT_CHECK_PETRIFICATION, 8s);

        if (IsHeroic())
            _events.ScheduleEvent(EVENT_CRYSTALS, 7s);
    }

    void StartPetrification()
    {
        std::vector<Creature*> guardians = GetStoneGuardians(me, _instance, true);

        // Only one guardian petrifies at a time
        for (Creature* guardian : guardians)
            for (uint32 spellId : PetrificationSpells)
                if (guardian->HasAura(spellId))
                    return;

        // Never the same guardian twice in a row, unless it is the only one left
        std::vector<Creature*> candidates;
        for (Creature* guardian : guardians)
            if (guardian->IsInCombat() && guardian->GetEntry() != _lastPetrifierEntry)
                candidates.push_back(guardian);

        if (candidates.empty())
            for (Creature* guardian : guardians)
                if (guardian->IsInCombat())
                    candidates.push_back(guardian);

        if (candidates.empty())
            return;

        Creature* petrifier = Trinity::Containers::SelectRandomContainerElement(candidates);
        if (petrifier->IsAIEnabled())
        {
            petrifier->AI()->DoAction(ACTION_PETRIFICATION);
            _lastPetrifierEntry = petrifier->GetEntry();
        }
    }

    void SummonLivingCrystals()
    {
        for (uint8 i = 0; i < 4; ++i)
            if (Creature* guardian = ObjectAccessor::GetCreature(*me, _instance->GetGuidData(StoneGuardEntries[i])))
                if (guardian->IsAlive())
                    me->SummonCreature(LivingCrystalEntries[i], LivingCrystalPos[i]);
    }

    bool AreAllPlayersPetrified() const
    {
        uint32 alivePlayers = 0;
        uint32 petrifiedPlayers = 0;

        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (!player->IsAlive() || player->IsGameMaster())
                return;

            ++alivePlayers;
            if (player->HasAura(SPELL_FULLY_PETRIFIED))
                ++petrifiedPlayers;
        });

        return alivePlayers && alivePlayers == petrifiedPlayers;
    }

    void UntileAll()
    {
        // The lit tiles are persistent area auras cast by the controller
        me->RemoveAllDynObjects();

        std::list<Creature*> tiles;
        me->GetCreatureListWithEntryInGrid(tiles, NPC_TILING_CREATURE, 200.0f);
        for (Creature* tile : tiles)
            if (tile->IsAIEnabled())
                tile->AI()->DoAction(ACTION_UNTILING);
    }

    void PowerDownTiles()
    {
        UntileAll();
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TILES_AURA_EFFECT);
    }

    void CleanUpFight()
    {
        _fightInProgress = false;
        _events.Reset();
        _summons.DespawnAll();
        _lastPetrifierEntry = 0;
        _powerDownCount = 0;

        if (IsHeroic())
            UntileAll();

        for (Creature* guardian : GetStoneGuardians(me, _instance, false))
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, guardian);

        RemoveStoneGuardPlayerAuras(_instance);
    }

    void FinishFight()
    {
        CleanUpFight();

        _instance->SetBossState(DATA_STONE_GUARD, DONE);

        if (Creature* cho = me->FindNearestCreature(NPC_LOREWALKER_CHO, 200.0f))
            if (cho->IsAIEnabled())
                cho->AI()->DoAction(ACTION_OPEN_STONEGUARD_DOOR);

        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            me->CastSpell(player, SPELL_STONE_GUARD_BONUS, true);
        });
    }

    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;
    uint32 _lastPetrifierEntry;
    uint8 _powerDownCount;
    bool _fightInProgress;
};

// 130395 - Jasper Chains: links two players, who are hurt while more than 10 yards apart
class spell_stone_guard_jasper_chains : public AuraScript
{
    PrepareAuraScript(spell_stone_guard_jasper_chains);

public:
    void SetLinkedPlayer(ObjectGuid const& guid)
    {
        _linkedPlayerGuid = guid;
    }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_JASPER_CHAINS_VISUAL, SPELL_JASPER_CHAINS_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        Player* linkedPlayer = ObjectAccessor::GetPlayer(*target, _linkedPlayerGuid);
        if (!linkedPlayer || !linkedPlayer->IsAlive() || !linkedPlayer->HasAura(GetId()))
        {
            Remove();
            return;
        }

        if (target->GetDistance(linkedPlayer) > float(aurEff->GetAmount()))
        {
            // The chain breaks after enough strain
            if (GetStackAmount() >= GetAura()->CalcMaxStackAmount())
            {
                Remove();
                return;
            }

            ModStackAmount(1);
            target->CastSpell(linkedPlayer, SPELL_JASPER_CHAINS_DAMAGE, true);
        }
        else
            target->CastSpell(linkedPlayer, SPELL_JASPER_CHAINS_VISUAL, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_stone_guard_jasper_chains::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    ObjectGuid _linkedPlayerGuid;
};

// 59915 - Jasper Guardian
// 60043 - Jade Guardian
// 60047 - Amethyst Guardian
// 60051 - Cobalt Guardian
struct boss_stone_guard_guardian : public BossAI
{
    boss_stone_guard_guardian(Creature* creature) : BossAI(creature, DATA_STONE_GUARD), _spells(GetGuardianSpells(creature->GetEntry())),
        _inTrueForm(false), _warnedForOverload(false) { }

    void Reset() override
    {
        _Reset();
        _inTrueForm = false;
        _warnedForOverload = false;

        me->SetReactState(REACT_DEFENSIVE);
        me->SetPowerType(POWER_ENERGY);
        me->SetPower(POWER_ENERGY, 0);
        // Energy is only gained in True Form, handled below
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);

        if (me->IsInWorld())
            instance->DoRemoveAurasDueToSpellOnPlayers(_spells.PetrificationBar);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        ApplyIdleState();
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        ApplyIdleState();
    }

    void JustEngagedWith(Unit* who) override
    {
        // Sets the encounter in progress; the instance then wakes every guardian with ACTION_ENTER_COMBAT
        BossAI::JustEngagedWith(who);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // One guardian evading fails the whole encounter; the instance makes the others evade too
        if (instance->GetBossState(DATA_STONE_GUARD) == IN_PROGRESS)
            instance->SetBossState(DATA_STONE_GUARD, FAIL);

        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* summon) override
    {
        // Cobalt Mines must not be put in combat: they would chase and melee
        summons.Summon(summon);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!damage || !me->IsAlive())
            return;

        Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;

        // The guardians share their health: the damage is mirrored on the others
        std::vector<Creature*> others;
        for (Creature* guardian : GetStoneGuardians(me, instance, true))
            if (guardian != me)
                others.push_back(guardian);

        for (Creature* guardian : others)
            if (player && !guardian->hasLootRecipient())
                guardian->SetTappedBy(player);

        if (damage >= me->GetHealth())
        {
            // Killing blow: all guardians die together. Their health was lowered by this script, not by players,
            // so drop the player damage requirement for their loot.
            me->LowerPlayerDamageReq(me->GetMaxHealth());
            for (Creature* guardian : others)
            {
                guardian->LowerPlayerDamageReq(guardian->GetMaxHealth());
                Unit::Kill(attacker ? attacker : me, guardian);
            }
            return;
        }

        for (Creature* guardian : others)
            if (damage < guardian->GetHealth())
                guardian->ModifyHealth(-int32(damage));

        if (IsHeroic())
            if (Creature* controller = GetStoneGuardController(me, instance))
                if (controller->IsAIEnabled())
                    controller->AI()->SetData(SG_DATA_GUARDIAN_HEALTH_PCT, uint32((me->GetHealth() - damage) * 100 / me->GetMaxHealth()));
    }

    void JustDied(Unit* /*killer*/) override
    {
        // The controller sets the encounter to DONE once every guardian is dead
        events.Reset();
        summons.DespawnAll();
        me->RemoveAllAreaTriggers();
        instance->DoRemoveAurasDueToSpellOnPlayers(_spells.PetrificationBar);

        if (Creature* controller = GetStoneGuardController(me, instance))
            if (controller->IsAIEnabled())
                controller->AI()->DoAction(ACTION_GUARDIAN_DIED);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENTER_COMBAT:
                if (!me->IsAlive())
                    break;

                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveAurasDueToSpell(SPELL_SOLID_STONE);
                me->RemoveAurasDueToSpell(SPELL_ANIM_SIT);
                DoZoneInCombat();

                events.Reset();
                events.ScheduleEvent(EVENT_CHECK_NEAR_GUARDIANS, 2500ms);
                events.ScheduleEvent(EVENT_CHECK_ENERGY, 1s);
                events.ScheduleEvent(EVENT_REND_FLESH, 5s);
                events.ScheduleEvent(EVENT_MAIN_ATTACK, 10s);
                events.ScheduleEvent(EVENT_ENRAGE, 7min);
                break;
            case ACTION_PETRIFICATION:
                Talk(SAY_PETRIFICATION);
                DoCastSelf(_spells.Petrification, true);
                instance->DoCastSpellOnPlayers(_spells.PetrificationBar);
                break;
            case ACTION_FAIL:
                if (me->IsAlive() && !me->IsInEvadeMode())
                    EnterEvadeMode(EvadeReason::Other);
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
            switch (eventId)
            {
                case EVENT_CHECK_NEAR_GUARDIANS:
                    UpdateTrueForm();
                    events.ScheduleEvent(EVENT_CHECK_NEAR_GUARDIANS, 2s);
                    break;
                case EVENT_CHECK_ENERGY:
                    CheckEnergy();
                    events.ScheduleEvent(EVENT_CHECK_ENERGY, 1s);
                    break;
                case EVENT_REND_FLESH:
                    if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat))
                        DoCast(victim, SPELL_REND_FLESH);
                    events.ScheduleEvent(EVENT_REND_FLESH, 20s, 25s);
                    break;
                case EVENT_MAIN_ATTACK:
                    // The guardians only use their signature ability while in True Form
                    if (!_inTrueForm)
                    {
                        events.ScheduleEvent(EVENT_MAIN_ATTACK, 2s);
                        break;
                    }
                    events.ScheduleEvent(EVENT_MAIN_ATTACK, DoMainAttack());
                    break;
                case EVENT_ENRAGE:
                    DoCastSelf(SPELL_MSV_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ApplyIdleState()
    {
        DoCastSelf(SPELL_SOLID_STONE, true);
        DoCastSelf(SPELL_ANIM_SIT, true);
        DoCastSelf(SPELL_ZERO_ENERGY, true);
    }

    bool HasGuardianNearby() const
    {
        for (uint32 entry : StoneGuardEntries)
            if (entry != me->GetEntry())
                if (me->FindNearestCreature(entry, 12.0f, true))
                    return true;

        return false;
    }

    void UpdateTrueForm()
    {
        if (HasGuardianNearby())
        {
            // True Form: the guardian gains energy while another guardian stands close
            if (!_inTrueForm)
            {
                me->RemoveAurasDueToSpell(SPELL_SOLID_STONE);
                DoCastSelf(_spells.TrueForm, true);
                _inTrueForm = true;
            }

            me->ModifyPower(POWER_ENERGY, SG_TRUE_FORM_ENERGY_PER_TICK);
            return;
        }

        if (!me->HasAura(SPELL_SOLID_STONE))
            DoCastSelf(SPELL_SOLID_STONE, true);

        if (_inTrueForm)
        {
            me->RemoveAurasDueToSpell(_spells.TrueForm);
            _inTrueForm = false;
        }

        // Energy slowly drains while the guardian stands alone, except in heroic
        if (!IsHeroic() && me->GetPower(POWER_ENERGY) > 0)
            me->ModifyPower(POWER_ENERGY, -1);
    }

    void CheckEnergy()
    {
        int32 energy = me->GetPower(POWER_ENERGY);
        if (energy >= me->GetMaxPower(POWER_ENERGY))
        {
            DoCastSelf(_spells.Overload);
            me->SetPower(POWER_ENERGY, 0);
            _warnedForOverload = false;

            // Overloading ends this guardian's petrification
            if (me->HasAura(_spells.Petrification))
            {
                me->RemoveAurasDueToSpell(_spells.Petrification);
                instance->DoRemoveAurasDueToSpellOnPlayers(_spells.PetrificationBar);

                if (Creature* controller = GetStoneGuardController(me, instance))
                    if (controller->IsAIEnabled())
                        controller->AI()->DoAction(ACTION_STOP_PETRIFY);
            }
        }
        else if (energy >= SG_OVERLOAD_WARNING_ENERGY && !_warnedForOverload)
        {
            Talk(SAY_ABOUT_TO_OVERLOAD);
            _warnedForOverload = true;
        }
    }

    Milliseconds DoMainAttack()
    {
        switch (me->GetEntry())
        {
            case NPC_JADE:
                DoCastSelf(SPELL_JADE_SHARDS);
                return 8s;
            case NPC_AMETHYST:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_AMETHYST_POOL);
                return 10s;
            case NPC_COBALT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_COBALT_MINE);
                return 10s;
            case NPC_JASPER:
                CastJasperChains();
                return 10s;
            default:
                return 10s;
        }
    }

    void CastJasperChains()
    {
        // Tanks (anyone a guardian is attacking) are never chained
        GuidSet tanks;
        for (Creature* guardian : GetStoneGuardians(me, instance, true))
            if (Unit* victim = guardian->GetVictim())
                tanks.insert(victim->GetGUID());

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 100.0f);
        std::vector<Player*> candidates;
        for (Player* player : players)
            if (!player->IsGameMaster() && !player->HasAura(SPELL_JASPER_CHAINS) && !player->HasAura(SPELL_FULLY_PETRIFIED)
                && !tanks.count(player->GetGUID()))
                candidates.push_back(player);

        Trinity::Containers::RandomShuffle(candidates);

        for (std::size_t pair = 0; pair < SG_JASPER_CHAINS_PAIRS && candidates.size() >= (pair + 1) * 2; ++pair)
        {
            Player* first = candidates[pair * 2];
            Player* second = candidates[pair * 2 + 1];

            Aura* firstChain = me->AddAura(SPELL_JASPER_CHAINS, first);
            Aura* secondChain = me->AddAura(SPELL_JASPER_CHAINS, second);
            if (!firstChain || !secondChain)
            {
                if (firstChain)
                    firstChain->Remove();
                if (secondChain)
                    secondChain->Remove();
                continue;
            }

            if (spell_stone_guard_jasper_chains* script = firstChain->GetScript<spell_stone_guard_jasper_chains>())
                script->SetLinkedPlayer(second->GetGUID());
            if (spell_stone_guard_jasper_chains* script = secondChain->GetScript<spell_stone_guard_jasper_chains>())
                script->SetLinkedPlayer(first->GetGUID());
        }
    }

    GuardianSpellSet const _spells;
    bool _inTrueForm;
    bool _warnedForOverload;
};

// 65803 - Cobalt Mine
struct npc_stone_guard_cobalt_mine : public ScriptedAI
{
    npc_stone_guard_cobalt_mine(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _exploded(false) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        SetCombatMovement(false);
        ScriptedAI::InitializeAI();
    }

    void Reset() override
    {
        _exploded = false;
        _events.Reset();
        _events.ScheduleEvent(EVENT_MINE_ARMED, 3s);
    }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_COBALT_MINE_VISUAL, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_exploded)
            return;

        if (!_instance || _instance->GetBossState(DATA_STONE_GUARD) != IN_PROGRESS)
        {
            _exploded = true;
            me->DespawnOrUnsummon();
            return;
        }

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MINE_ARMED:
                case EVENT_MINE_CHECK:
                    if (me->SelectNearestPlayer(5.0f))
                    {
                        DoCastSelf(SPELL_COBALT_MINE_EXPLOSION, true);
                        me->DespawnOrUnsummon(700ms);
                        _exploded = true;
                        return;
                    }
                    _events.ScheduleEvent(EVENT_MINE_CHECK, 250ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _exploded;
};

// 60304 - Living Cobalt Crystal
// 60306 - Living Jade Crystal
// 60307 - Living Jasper Crystal
// 60308 - Living Amethyst Crystal
struct npc_stone_guard_living_crystal : public ScriptedAI
{
    npc_stone_guard_living_crystal(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    // The spellclick spell has just given the clicker one stack of this crystal's aura
    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        Player* player = clicker->ToPlayer();
        if (!player)
            return;

        std::vector<Aura*> crystalAuras;
        for (uint32 spellId : LivingCrystalAuras)
            if (Aura* aura = player->GetAura(spellId))
                crystalAuras.push_back(aura);

        if (crystalAuras.empty())
            return;

        // A player carries one colour at a time: of two colours the weaker one goes
        if (crystalAuras.size() > 1)
        {
            Aura* weaker = crystalAuras[0]->GetStackAmount() > crystalAuras[1]->GetStackAmount() ? crystalAuras[1] : crystalAuras[0];
            weaker->Remove();
            return;
        }

        crystalAuras[0]->SetStackAmount(crystalAuras[0]->CalcMaxStackAmount());
    }
};

// 62026 - General Purpose Bunny ZTO: one floor tile of the Stone Guard room
struct npc_stone_guard_tiling_creature : public ScriptedAI
{
    npc_stone_guard_tiling_creature(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _activated(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _activated = false;
        _events.Reset();

        // Energized Tiles is a heroic mechanic: on other difficulties the tiles never scan
        if (IsHeroic())
            _events.ScheduleEvent(EVENT_TILING, 100ms);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TILING:
                Activate();
                break;
            case ACTION_UNTILING:
                if (_activated)
                {
                    _activated = false;
                    _events.RescheduleEvent(EVENT_TILING, 100ms);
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
                case EVENT_TILING:
                    if (_instance && _instance->GetBossState(DATA_STONE_GUARD) == IN_PROGRESS)
                        CheckPlayersOnTile();
                    if (!_activated)
                        _events.ScheduleEvent(EVENT_TILING, 100ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void CheckPlayersOnTile()
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 0.1f);

        for (Player* player : players)
        {
            for (uint32 spellId : LivingCrystalAuras)
            {
                if (Aura* crystal = player->GetAura(spellId))
                {
                    Activate();
                    // Lighting a tile costs one stack of the crystal
                    crystal->ModStackAmount(-1);
                    return;
                }
            }
        }
    }

    void Activate()
    {
        if (_activated)
            return;

        _activated = true;

        if (Creature* controller = GetStoneGuardController(me, _instance))
            controller->CastSpell(me, SPELL_TILES_DISPLAYED, true);

        // Every lit tile adds a stack of Energized Tiles to the whole raid
        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            if (!player->IsAlive())
                return;

            if (Aura* tiles = player->GetAura(SPELL_TILES_AURA_EFFECT))
                tiles->ModStackAmount(1);
            else
                me->AddAura(SPELL_TILES_AURA_EFFECT, player);
        });
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _activated;
};

// 115852 - Cobalt Petrification
// 116006 - Jade Petrification
// 116036 - Jasper Petrification
// 116057 - Amethyst Petrification
class spell_stone_guard_petrification : public AuraScript
{
    PrepareAuraScript(spell_stone_guard_petrification);

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ spellInfo->GetEffect(EFFECT_0).TriggerSpell, SPELL_FULLY_PETRIFIED });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // The triggered debuff has no radius: stack it on the players by hand
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        uint32 debuffId = aurEff->GetSpellEffectInfo().TriggerSpell;

        std::list<Player*> players;
        caster->GetPlayerListInGrid(players, 200.0f);

        for (Player* player : players)
        {
            if (player->HasAura(SPELL_FULLY_PETRIFIED))
                continue;

            uint8 stacks = uint8(SG_PETRIFICATION_STACKS_PER_TICK);
            Aura* debuff = player->GetAura(debuffId, caster->GetGUID());
            if (debuff)
                stacks = uint8(std::min<uint32>(debuff->GetStackAmount() + SG_PETRIFICATION_STACKS_PER_TICK, SG_PETRIFICATION_MAX_STACKS));
            else
                debuff = caster->AddAura(debuffId, player);

            if (!debuff)
                continue;

            debuff->SetStackAmount(stacks);
            debuff->RefreshDuration();
            player->SetPower(POWER_ALTERNATE_POWER, stacks);

            // The Zandalari Skullcharger trash casts these spells too, without the full petrification
            if (stacks >= SG_PETRIFICATION_MAX_STACKS && caster->GetEntry() != NPC_ZANDALARI_SKULLCHARGER)
                caster->AddAura(SPELL_FULLY_PETRIFIED, player);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_stone_guard_petrification::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 130404 - Jasper Chains (damage): scales with the victim's chain stacks
class spell_stone_guard_jasper_chains_damage : public SpellScript
{
    PrepareSpellScript(spell_stone_guard_jasper_chains_damage);

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& damage, int32& /*flatMod*/, float& /*pctMod*/) const
    {
        if (Aura const* chains = victim->GetAura(SPELL_JASPER_CHAINS))
            damage *= chains->GetStackAmount();
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_stone_guard_jasper_chains_damage::CalculateDamage);
    }
};

// 116541 - Energized Tiles: only lasts while a heroic Stone Guard fight is in progress
class spell_stone_guard_energized_tiles : public AuraScript
{
    PrepareAuraScript(spell_stone_guard_energized_tiles);

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* owner = GetUnitOwner();
        InstanceScript* instance = owner->GetInstanceScript();
        if (owner->GetMapId() != 1008 || !instance || instance->GetBossState(DATA_STONE_GUARD) != IN_PROGRESS || !owner->GetMap()->IsHeroic())
            SetDuration(1); // expires on the next aura update; removing it inside its own apply handler is unsafe
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_stone_guard_energized_tiles::AfterApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 116235 - Amethyst Pool
struct at_stone_guard_amethyst_pool : public AreaTriggerAI
{
    at_stone_guard_amethyst_pool(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAttackTarget(unit))
            return;

        if (!unit->HasAura(SPELL_AMETHYST_POOL_DOT, caster->GetGUID()))
            caster->CastSpell(unit, SPELL_AMETHYST_POOL_DOT, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        // Another pool of the same guardian may still cover the unit
        if (Unit* caster = at->GetCaster())
        {
            for (AreaTrigger* pool : caster->GetAreaTriggers(SPELL_AMETHYST_POOL))
                if (pool != at && pool->GetInsideUnits().count(unit->GetGUID()))
                    return;

            unit->RemoveAurasDueToSpell(SPELL_AMETHYST_POOL_DOT, caster->GetGUID());
            return;
        }

        unit->RemoveAurasDueToSpell(SPELL_AMETHYST_POOL_DOT);
    }
};

void AddSC_boss_stone_guard()
{
    RegisterMogushanVaultCreatureAI(boss_stone_guard_controller);
    RegisterMogushanVaultCreatureAI(boss_stone_guard_guardian);
    RegisterMogushanVaultCreatureAI(npc_stone_guard_cobalt_mine);
    RegisterMogushanVaultCreatureAI(npc_stone_guard_living_crystal);
    RegisterMogushanVaultCreatureAI(npc_stone_guard_tiling_creature);
    RegisterSpellScript(spell_stone_guard_petrification);
    RegisterSpellScript(spell_stone_guard_jasper_chains);
    RegisterSpellScript(spell_stone_guard_jasper_chains_damage);
    RegisterSpellScript(spell_stone_guard_energized_tiles);
    RegisterAreaTriggerAI(at_stone_guard_amethyst_pool);
}
