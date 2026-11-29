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
#include "terrace_of_endless_spring.h"
#include "Containers.h"
#include "GameObject.h"
#include "GridNotifiers.h"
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
#include <algorithm>
#include <vector>

enum ProtectorsSpells
{
    // Shared
    SPELL_SHA_CORRUPTION                = 117052,   // a Protector died: +25% damage per stack (max 2) and the next ability tier
    SPELL_SHA_MASK                      = 118221,
    SPELL_OVERWHELMING_CORRUPTION       = 117351,   // last Asani / Regail
    SPELL_OVERWHELMING_CORRUPTION_STACK = 117353,

    // Protector Kaolan
    SPELL_TOUCH_OF_SHA                  = 117519,
    SPELL_DEFILED_GROUND_SUMMON         = 117986,
    SPELL_DEFILED_GROUND_VISUAL         = 117989,
    SPELL_DEFILED_GROUND_STACKS         = 118091,
    SPELL_EXPEL_CORRUPTION_SUMMON       = 117975,
    SPELL_EXPEL_CORRUPTION_VISUAL       = 117943,

    // Ancient Regail
    SPELL_LIGHTNING_BOLT                = 117187,
    SPELL_LIGHTNING_PRISON              = 111850,
    SPELL_LIGHTNING_PRISON_STUN         = 117436,
    SPELL_LIGHTNING_STORM               = 118077,
    SPELL_LIGHTNING_STORM_RING_1        = 118064,
    SPELL_LIGHTNING_STORM_RING_2        = 118040,
    SPELL_LIGHTNING_STORM_RING_3        = 118053,
    SPELL_LIGHTNING_STORM_RING_4        = 118054,
    SPELL_LIGHTNING_STORM_RING_5        = 118055,
    SPELL_LIGHTNING_STORM_DAMAGE_1      = 118003,
    SPELL_LIGHTNING_STORM_DAMAGE_2      = 118004,
    SPELL_LIGHTNING_STORM_DAMAGE_3      = 118005,
    SPELL_LIGHTNING_STORM_DAMAGE_4      = 118007,
    SPELL_LIGHTNING_STORM_DAMAGE_5      = 118008,

    // Ancient Asani
    SPELL_WATER_BOLT                    = 118312,
    SPELL_CLEANSING_WATERS_SUMMON       = 117309,
    SPELL_CLEANSING_WATERS_VISUAL       = 117250,
    SPELL_CLEANSING_WATERS_REGEN        = 117283,
    SPELL_CORRUPTING_WATERS_SUMMON      = 117227,
    SPELL_CORRUPTING_WATERS_AURA        = 117217,
    SPELL_PURIFIED                      = 117235,

    // Minion of Fear (heroic)
    SPELL_CORRUPTED_ESSENCE             = 118191,
    SPELL_ESSENCE_OF_FEAR               = 118198,
    SPELL_GREATER_CORRUPTED_ESSENCE     = 117905,
    SPELL_GREATER_ESSENCE_OF_FEAR       = 118186
};

enum ProtectorsCreatures
{
    NPC_CLEANSING_WATERS                = 60646,
    NPC_CORRUPTED_WATERS                = 60621
};

enum ProtectorsActions
{
    // Protectors (ACTION_INTRO_FINISHED comes from the header)
    ACTION_PROTECTORS_TIER_ONE          = 10,   // the first Protector died
    ACTION_PROTECTORS_TIER_TWO          = 11,   // the second Protector died
    ACTION_PROTECTORS_DESPAWN_SUMMONS   = 12,

    // Minion of Fear Controller
    ACTION_MINION_CONTROLLER_START      = 13,
    ACTION_MINION_CONTROLLER_STOP       = 14
};

enum ProtectorsEvents
{
    // Shared
    EVENT_BERSERK                       = 1,
    EVENT_KEEP_COUNCIL_ENGAGED,
    EVENT_OVERWHELMING_CORRUPTION,

    // Protector Kaolan
    EVENT_TOUCH_OF_SHA,
    EVENT_DEFILED_GROUND,
    EVENT_EXPEL_CORRUPTION,

    // Ancient Regail
    EVENT_LIGHTNING_BOLT,
    EVENT_LIGHTNING_PRISON,
    EVENT_LIGHTNING_STORM,

    // Ancient Asani
    EVENT_WATER_BOLT,
    EVENT_CLEANSING_WATERS,
    EVENT_CORRUPTING_WATERS,

    // Adds
    EVENT_CLEANSING_WATERS_PULSE,
    EVENT_CLEANSING_WATERS_DESPAWN,
    EVENT_SPAWN_MINION_OF_FEAR,
    EVENT_MINION_CHECK_PROTECTOR
};

constexpr float PROTECTORS_ENTRANCE_ORIENTATION = 4.723f;

constexpr uint32 ProtectorEntries[] = { NPC_ANCIENT_ASANI, NPC_ANCIENT_REGAIL, NPC_PROTECTOR_KAOLAN };

// Auras the encounter leaves on players, cleared on a wipe and when the council is defeated
constexpr uint32 ProtectorsPlayerAuras[] =
{
    SPELL_TOUCH_OF_SHA, SPELL_DEFILED_GROUND_STACKS, SPELL_OVERWHELMING_CORRUPTION_STACK, SPELL_LIGHTNING_PRISON_STUN, SPELL_CORRUPTED_ESSENCE
};

static Creature* GetProtector(WorldObject const* searcher, InstanceScript const* instance, uint32 entry)
{
    return ObjectAccessor::GetCreature(*searcher, instance->GetGuidData(entry));
}

static std::vector<Creature*> GetLivingProtectors(WorldObject const* searcher, InstanceScript const* instance, Creature const* except = nullptr)
{
    std::vector<Creature*> protectors;
    for (uint32 entry : ProtectorEntries)
        if (Creature* protector = GetProtector(searcher, instance, entry))
            if (protector != except && protector->IsAlive())
                protectors.push_back(protector);

    return protectors;
}

static void CouncilProtectorAction(Creature* protector, int32 action)
{
    if (protector->IsAIEnabled())
        protector->AI()->DoAction(action);
}

static void MinionControllerAction(WorldObject const* searcher, InstanceScript const* instance, int32 action)
{
    if (Creature* controller = ObjectAccessor::GetCreature(*searcher, instance->GetGuidData(NPC_MINION_OF_FEAR_CONTROLLER)))
        if (controller->IsAIEnabled())
            controller->AI()->DoAction(action);
}

// Shared logic of the three Protectors. They are one encounter (DATA_PROTECTORS): pulling one pulls all, each death
// empowers the survivors with the next ability tier, the last death ends the encounter and only the last one has loot.
// A wipe is handled exactly once, by whichever Protector evades first (it moves the encounter to FAIL before anything
// else, so the evades it triggers on the others do not repeat it).
struct boss_protectors_of_the_endless_base : public BossAI
{
    boss_protectors_of_the_endless_base(Creature* creature) : BossAI(creature, DATA_PROTECTORS) { }

    void Reset() override
    {
        _Reset();

        // Only the Protector that dies last carries the loot: it gets it back when the second one dies
        me->SetCanHaveLoot(false);

        if (!me->HasAura(SPELL_SHA_MASK))
            DoCastSelf(SPELL_SHA_MASK, true);

        if (instance->GetData(DATA_INTRO_DONE) != DONE)
        {
            // Springtender Ashani's apparitions are still up: the Protectors cannot be fought yet
            me->SetImmuneToPC(true);
            me->SetReactState(REACT_PASSIVE);
            SetCouncilVortexState(GO_STATE_READY);
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        bool const councilStarting = instance->GetBossState(DATA_PROTECTORS) != IN_PROGRESS;

        BossAI::JustEngagedWith(who);
        if (instance->GetBossState(DATA_PROTECTORS) != IN_PROGRESS)
            return; // evaded on a sequence break

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();

        events.ScheduleEvent(EVENT_BERSERK, 8min);
        events.ScheduleEvent(EVENT_KEEP_COUNCIL_ENGAGED, 5s);

        if (!councilStarting)
            return;

        // Whoever is pulled first brings the other two and the heroic Minions of Fear in
        for (Creature* protector : GetLivingProtectors(me, instance, me))
            DoZoneInCombat(protector);

        MinionControllerAction(me, instance, ACTION_MINION_CONTROLLER_START);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        WipeCouncil();
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        OnProtectorDied();

        std::vector<Creature*> survivors = GetLivingProtectors(me, instance, me);
        if (survivors.empty())
        {
            DefeatCouncil();
            return;
        }

        int32 const tierAction = survivors.size() == 2 ? ACTION_PROTECTORS_TIER_ONE : ACTION_PROTECTORS_TIER_TWO;
        for (Creature* survivor : survivors)
        {
            survivor->AddAura(SPELL_SHA_CORRUPTION, survivor);
            survivor->SetFullHealth();
            if (survivors.size() == 1)
                survivor->SetCanHaveLoot(true);

            CouncilProtectorAction(survivor, tierAction);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_INTRO_FINISHED:
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                if (!me->IsEngaged())
                    me->SetFacingTo(PROTECTORS_ENTRANCE_ORIENTATION);
                SetCouncilVortexState(GO_STATE_ACTIVE);
                break;
            case ACTION_PROTECTORS_TIER_ONE:
                OnTierOne();
                break;
            case ACTION_PROTECTORS_TIER_TWO:
                OnTierTwo();
                break;
            case ACTION_PROTECTORS_DESPAWN_SUMMONS:
                summons.DespawnAll();
                break;
            default:
                break;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BERSERK:
                DoCastSelf(SPELL_TOES_BERSERK, true);
                break;
            case EVENT_KEEP_COUNCIL_ENGAGED:
                // A Protector that dropped out of combat is pulled back in instead of fighting it alone
                for (Creature* protector : GetLivingProtectors(me, instance, me))
                    if (!protector->IsEngaged())
                        DoZoneInCombat(protector);
                events.Repeat(5s);
                break;
            case EVENT_OVERWHELMING_CORRUPTION:
                DoCastSelf(SPELL_OVERWHELMING_CORRUPTION, true);
                break;
            default:
                ExecuteProtectorEvent(eventId);
                break;
        }
    }

protected:
    virtual void OnTierOne() { }
    virtual void OnTierTwo() { }
    virtual void OnProtectorDied() { }
    virtual void ExecuteProtectorEvent(uint32 /*eventId*/) { }

private:
    void SetCouncilVortexState(GOState state)
    {
        for (uint32 entry : { GOB_COUNCILS_VORTEX, GOB_WALL_OF_COUNCILS_VORTEX })
            if (GameObject* go = ObjectAccessor::GetGameObject(*me, instance->GetGuidData(entry)))
                go->SetGoState(state);
    }

    static void RemovePlayerAuras(InstanceScript* instance)
    {
        for (uint32 spellId : ProtectorsPlayerAuras)
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void WipeCouncil()
    {
        if (instance->GetBossState(DATA_PROTECTORS) != IN_PROGRESS)
            return;

        instance->SetBossState(DATA_PROTECTORS, FAIL);
        RemovePlayerAuras(instance);
        MinionControllerAction(me, instance, ACTION_MINION_CONTROLLER_STOP);

        for (uint32 entry : ProtectorEntries)
        {
            Creature* protector = GetProtector(me, instance, entry);
            if (!protector || protector == me)
                continue;

            if (!protector->IsAlive())
            {
                // Its summons outlived it; clear them before the corpse is replaced
                CouncilProtectorAction(protector, ACTION_PROTECTORS_DESPAWN_SUMMONS);
                protector->Respawn(true);
            }
            else if (protector->IsAIEnabled() && protector->IsEngaged())
                protector->AI()->EnterEvadeMode(EvadeReason::Other);
        }
    }

    void DefeatCouncil()
    {
        _JustDied();
        RemovePlayerAuras(instance);
        MinionControllerAction(me, instance, ACTION_MINION_CONTROLLER_STOP);

        for (uint32 entry : ProtectorEntries)
            if (Creature* protector = GetProtector(me, instance, entry))
                if (protector != me)
                    CouncilProtectorAction(protector, ACTION_PROTECTORS_DESPAWN_SUMMONS);
    }
};

// Ancient Regail - 60585
struct boss_ancient_regail : public boss_protectors_of_the_endless_base
{
    boss_ancient_regail(Creature* creature) : boss_protectors_of_the_endless_base(creature) { }

    void ScheduleTasks() override
    {
        events.ScheduleEvent(EVENT_LIGHTNING_BOLT, 5s);
        events.ScheduleEvent(EVENT_LIGHTNING_PRISON, 20s);
    }

protected:
    void OnTierOne() override
    {
        events.ScheduleEvent(EVENT_LIGHTNING_STORM, 50s);
    }

    void OnTierTwo() override
    {
        events.ScheduleEvent(EVENT_OVERWHELMING_CORRUPTION, 5s);
    }

    void ExecuteProtectorEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_LIGHTNING_BOLT:
                DoCastVictim(SPELL_LIGHTNING_BOLT);
                events.Repeat(3s);
                break;
            case EVENT_LIGHTNING_PRISON:
                DoCastSelf(SPELL_LIGHTNING_PRISON, true);
                events.Repeat(20s);
                break;
            case EVENT_LIGHTNING_STORM:
                DoCastSelf(SPELL_LIGHTNING_STORM);
                events.Repeat(50s);
                break;
            default:
                break;
        }
    }
};

// Ancient Asani - 60586
struct boss_ancient_asani : public boss_protectors_of_the_endless_base
{
    boss_ancient_asani(Creature* creature) : boss_protectors_of_the_endless_base(creature) { }

    void ScheduleTasks() override
    {
        events.ScheduleEvent(EVENT_WATER_BOLT, 5s);
        events.ScheduleEvent(EVENT_CLEANSING_WATERS, 32500ms);
    }

protected:
    void OnTierOne() override
    {
        events.ScheduleEvent(EVENT_CORRUPTING_WATERS, 10s);
    }

    void OnTierTwo() override
    {
        events.ScheduleEvent(EVENT_OVERWHELMING_CORRUPTION, 5s);
    }

    void ExecuteProtectorEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WATER_BOLT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_WATER_BOLT);
                events.Repeat(1s);
                break;
            case EVENT_CLEANSING_WATERS:
            {
                // "Summons a globe of Cleansing Waters at an ally's location"
                std::vector<Creature*> protectors = GetLivingProtectors(me, instance);
                Creature* target = protectors.empty() ? me : Trinity::Containers::SelectRandomContainerElement(protectors);
                DoCast(target, SPELL_CLEANSING_WATERS_SUMMON);
                events.Repeat(32500ms);
                break;
            }
            case EVENT_CORRUPTING_WATERS:
                DoCastSelf(SPELL_CORRUPTING_WATERS_SUMMON);
                events.Repeat(42s);
                break;
            default:
                break;
        }
    }
};

// Protector Kaolan - 60583
struct boss_protector_kaolan : public boss_protectors_of_the_endless_base
{
    boss_protector_kaolan(Creature* creature) : boss_protectors_of_the_endless_base(creature) { }

    void ScheduleTasks() override
    {
        events.ScheduleEvent(EVENT_TOUCH_OF_SHA, 20s);
    }

protected:
    void OnTierOne() override
    {
        events.ScheduleEvent(EVENT_DEFILED_GROUND, 5s);
    }

    void OnTierTwo() override
    {
        events.ScheduleEvent(EVENT_EXPEL_CORRUPTION, 5s, 10s);
    }

    void OnProtectorDied() override
    {
        // Touch of Sha has no duration: it ends with Kaolan
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TOUCH_OF_SHA);
    }

    void ExecuteProtectorEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_TOUCH_OF_SHA:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, true, -SPELL_TOUCH_OF_SHA))
                    DoCast(target, SPELL_TOUCH_OF_SHA);
                events.Repeat(20s);
                break;
            case EVENT_DEFILED_GROUND:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                    DoCast(target, SPELL_DEFILED_GROUND_SUMMON, true);
                events.Repeat(15s);
                break;
            case EVENT_EXPEL_CORRUPTION:
                DoCastSelf(SPELL_EXPEL_CORRUPTION_SUMMON);
                events.Repeat(38500ms);
                break;
            default:
                break;
        }
    }
};

// Base for the stationary ground effects summoned by the Protectors
struct npc_toes_protectors_ground_effect : public ScriptedAI
{
    npc_toes_protectors_ground_effect(Creature* creature, uint32 spellId) : ScriptedAI(creature), _spellId(spellId) { }

    void Reset() override
    {
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        DoCastSelf(_spellId, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    uint32 _spellId;
};

// Defiled Ground (Fissure) - 60906
struct npc_toes_defiled_ground : public npc_toes_protectors_ground_effect
{
    npc_toes_defiled_ground(Creature* creature) : npc_toes_protectors_ground_effect(creature, SPELL_DEFILED_GROUND_VISUAL) { }
};

// Coalesced Corruption - 60886
struct npc_toes_coalesced_corruption : public npc_toes_protectors_ground_effect
{
    npc_toes_coalesced_corruption(Creature* creature) : npc_toes_protectors_ground_effect(creature, SPELL_EXPEL_CORRUPTION_VISUAL) { }
};

// Cleansing Waters - 60646
struct npc_toes_cleansing_waters : public ScriptedAI
{
    npc_toes_cleansing_waters(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        me->SetCorpseDelay(0);

        DoCastSelf(SPELL_CLEANSING_WATERS_VISUAL, true);
        DoCastSelf(SPELL_CLEANSING_WATERS_REGEN, true);

        _events.Reset();
        _events.ScheduleEvent(EVENT_CLEANSING_WATERS_PULSE, 1s);
        _events.ScheduleEvent(EVENT_CLEANSING_WATERS_DESPAWN, 8s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CLEANSING_WATERS_PULSE:
                    // Protectors that step into the globe later still get it (spell_toes_cleansing_waters_regen skips the others)
                    DoCastSelf(SPELL_CLEANSING_WATERS_REGEN, true);
                    _events.Repeat(1s);
                    break;
                case EVENT_CLEANSING_WATERS_DESPAWN:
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

// Corrupted Waters - 60621
struct npc_toes_corrupted_waters : public ScriptedAI
{
    npc_toes_corrupted_waters(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        me->SetCanMelee(false);
        DoCastSelf(SPELL_CORRUPTING_WATERS_AURA, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_PURIFIED, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// Minion of Fear - 60885 (heroic): flies to the most wounded Protector and empowers it, or empowers nearby players when killed
struct npc_toes_minion_of_fear : public ScriptedAI
{
    npc_toes_minion_of_fear(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _reachedProtector(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.ScheduleEvent(EVENT_MINION_CHECK_PROTECTOR, 0s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!_reachedProtector)
            DoCastSelf(SPELL_CORRUPTED_ESSENCE, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_MINION_CHECK_PROTECTOR)
                continue;

            Creature* protector = ObjectAccessor::GetCreature(*me, _protectorGuid);
            if (!protector || !protector->IsAlive())
            {
                protector = SelectProtector();
                if (!protector)
                {
                    me->DespawnOrUnsummon();
                    return;
                }

                _protectorGuid = protector->GetGUID();
                me->GetMotionMaster()->Clear();
                me->GetMotionMaster()->MoveFollow(protector, 0.0f, 0.0f);
            }

            if (me->IsWithinDistInMap(protector, 3.0f))
            {
                _reachedProtector = true;
                me->AddAura(SPELL_GREATER_CORRUPTED_ESSENCE, protector);
                me->DespawnOrUnsummon();
                return;
            }

            _events.Repeat(500ms);
        }
    }

private:
    Creature* SelectProtector() const
    {
        if (!_instance)
            return nullptr;

        std::vector<Creature*> protectors = GetLivingProtectors(me, _instance);
        if (protectors.empty())
            return nullptr;

        return *std::min_element(protectors.begin(), protectors.end(), [](Creature const* a, Creature const* b)
        {
            return a->GetHealthPct() < b->GetHealthPct();
        });
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _protectorGuid;
    bool _reachedProtector;
};

// Minion of Fear Controller - 60957: spawns the Minions of Fear on heroic while the Protectors are fought
struct npc_toes_minion_of_fear_controller : public ScriptedAI
{
    npc_toes_minion_of_fear_controller(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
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
        switch (action)
        {
            case ACTION_MINION_CONTROLLER_START:
                _events.Reset();
                if (me->GetMap()->IsHeroic())
                    _events.ScheduleEvent(EVENT_SPAWN_MINION_OF_FEAR, 18s);
                break;
            case ACTION_MINION_CONTROLLER_STOP:
                _events.Reset();
                _summons.DespawnAll();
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
            if (eventId != EVENT_SPAWN_MINION_OF_FEAR)
                continue;

            me->SummonCreature(NPC_MINION_OF_FEAR, me->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
            _events.Repeat(18s);
        }
    }

private:
    EventMap _events;
    SummonList _summons;
};

// Defiled Ground (damage) - 117988: each stack of 118091 raises the damage taken from Defiled Ground
class spell_toes_defiled_ground_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEFILED_GROUND_STACKS });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (AuraEffect const* stacks = GetHitUnit()->GetAuraEffect(SPELL_DEFILED_GROUND_STACKS, EFFECT_0))
        {
            int32 damage = GetHitDamage();
            AddPct(damage, stacks->GetAmount());
            SetHitDamage(damage);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_toes_defiled_ground_damage::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Expelled Corruption (damage) - 117955: the damage decreases with the distance to the source
class spell_toes_expelled_corruption : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        float const radius = GetEffectInfo().CalcRadius(GetCaster());
        if (radius <= 0.0f)
            return;

        float const distance = GetCaster()->GetExactDist2d(GetHitUnit());
        SetHitDamage(int32(GetHitDamage() * std::max(0.0f, 1.0f - distance / radius)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_toes_expelled_corruption::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Lightning Storm - 118077: starts the first ring
class spell_toes_lightning_storm : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIGHTNING_STORM_RING_1 });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_LIGHTNING_STORM_RING_1, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_toes_lightning_storm::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Lightning Storm rings - 118064, 118040, 118053, 118054, 118055: when a ring expires it strikes and the next one starts
class spell_toes_lightning_storm_ring : public AuraScript
{
    struct RingStep
    {
        uint32 Ring;
        uint32 Damage;
        uint32 Next;
    };

    static constexpr RingStep Steps[] =
    {
        { SPELL_LIGHTNING_STORM_RING_1, SPELL_LIGHTNING_STORM_DAMAGE_1, SPELL_LIGHTNING_STORM_RING_2 },
        { SPELL_LIGHTNING_STORM_RING_2, SPELL_LIGHTNING_STORM_DAMAGE_2, SPELL_LIGHTNING_STORM_RING_3 },
        { SPELL_LIGHTNING_STORM_RING_3, SPELL_LIGHTNING_STORM_DAMAGE_3, SPELL_LIGHTNING_STORM_RING_4 },
        { SPELL_LIGHTNING_STORM_RING_4, SPELL_LIGHTNING_STORM_DAMAGE_4, SPELL_LIGHTNING_STORM_RING_5 },
        { SPELL_LIGHTNING_STORM_RING_5, SPELL_LIGHTNING_STORM_DAMAGE_5, 0 }
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIGHTNING_STORM_RING_2, SPELL_LIGHTNING_STORM_RING_3, SPELL_LIGHTNING_STORM_RING_4,
            SPELL_LIGHTNING_STORM_RING_5, SPELL_LIGHTNING_STORM_DAMAGE_1, SPELL_LIGHTNING_STORM_DAMAGE_2, SPELL_LIGHTNING_STORM_DAMAGE_3,
            SPELL_LIGHTNING_STORM_DAMAGE_4, SPELL_LIGHTNING_STORM_DAMAGE_5 });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Only a ring that ran out strikes: death, evade or a dispel stop the storm
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        for (RingStep const& step : Steps)
        {
            if (step.Ring != GetId())
                continue;

            target->CastSpell(target, step.Damage, true);
            if (step.Next)
                target->CastSpell(target, step.Next, true);
            break;
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_toes_lightning_storm_ring::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Lightning Storm (damage) - 118004, 118005, 118007, 118008: only players inside the ring are struck.
// The ring is the RadiusMin..RadiusMax of the effect's radius entry (the engine itself would search RadiusMin only).
class spell_toes_lightning_storm_damage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } }) && spellInfo->GetEffect(EFFECT_0).TargetBRadiusEntry;
    }

    void SelectRing(std::list<WorldObject*>& targets)
    {
        targets.clear();

        Unit* caster = GetCaster();
        SpellRadiusEntry const* ring = GetEffectInfo(EFFECT_0).TargetBRadiusEntry;
        caster->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (!player->IsAlive() || !caster->IsValidAttackTarget(player))
                return;

            float const distance = player->GetExactDist2d(caster);
            if (distance >= ring->RadiusMin && distance <= ring->RadiusMax)
                targets.push_back(player);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_toes_lightning_storm_damage::SelectRing, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Lightning Prison - 111850: 2 targets (3 in 25-player raids)
class spell_toes_lightning_prison : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Map const* map = GetCaster()->GetMap();
        Trinity::Containers::RandomResize(targets, (map->Is25ManRaid() || map->IsLFR()) ? 3 : 2);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_toes_lightning_prison::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Corrupted Essence - 118191: released by a dying Minion of Fear onto the 2 (5 in 25-player raids) nearest players
class spell_toes_corrupted_essence : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));

        Map const* map = GetCaster()->GetMap();
        std::size_t const count = (map->Is25ManRaid() || map->IsLFR()) ? 5 : 2;
        if (targets.size() > count)
            targets.resize(count);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_toes_corrupted_essence::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Corrupted Essence - 118191 and Greater Corrupted Essence - 117905: at the maximum stack the essence is unleashed
class spell_toes_corrupted_essence_unleash : public AuraScript
{
    static uint32 GetUnleashSpellId(uint32 essenceSpellId)
    {
        return essenceSpellId == SPELL_GREATER_CORRUPTED_ESSENCE ? SPELL_GREATER_ESSENCE_OF_FEAR : SPELL_ESSENCE_OF_FEAR;
    }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ GetUnleashSpellId(spellInfo->Id) });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (GetStackAmount() < GetSpellInfo()->StackAmount)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, GetUnleashSpellId(GetId()), true);
        Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_toes_corrupted_essence_unleash::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Cleansing Waters - 117283: a Protector already healed by the globe is not refreshed
class spell_toes_cleansing_waters_regen : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_CLEANSING_WATERS_REGEN));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_toes_cleansing_waters_regen::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_boss_protectors_of_the_endless()
{
    RegisterTerraceOfEndlessSpringCreatureAI(boss_ancient_regail);
    RegisterTerraceOfEndlessSpringCreatureAI(boss_ancient_asani);
    RegisterTerraceOfEndlessSpringCreatureAI(boss_protector_kaolan);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_defiled_ground);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_coalesced_corruption);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_cleansing_waters);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_corrupted_waters);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_minion_of_fear);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_minion_of_fear_controller);

    RegisterSpellScript(spell_toes_defiled_ground_damage);
    RegisterSpellScript(spell_toes_expelled_corruption);
    RegisterSpellScript(spell_toes_lightning_storm);
    RegisterSpellScript(spell_toes_lightning_storm_ring);
    RegisterSpellScript(spell_toes_lightning_storm_damage);
    RegisterSpellScript(spell_toes_lightning_prison);
    RegisterSpellAndAuraScriptPair(spell_toes_corrupted_essence, spell_toes_corrupted_essence_unleash);
    RegisterSpellScriptWithArgs(spell_toes_corrupted_essence_unleash, "spell_toes_greater_corrupted_essence");
    RegisterSpellScript(spell_toes_cleansing_waters_regen);
}
