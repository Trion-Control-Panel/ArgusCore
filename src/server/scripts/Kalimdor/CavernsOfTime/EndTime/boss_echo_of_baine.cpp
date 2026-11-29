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
#include "end_time.h"
#include "Containers.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

enum BaineSpells
{
    SPELL_THROW_TOTEM               = 101615,
    SPELL_PULVERIZE                 = 101625,
    SPELL_PULVERIZE_JUMP            = 101626,   // jumps to the target, Pulverize (101627) on arrival breaks the platform
    SPELL_MOLTEN_AXE                = 101836,
    SPELL_THROW_TOTEM_BACK          = 101603,
    SPELL_MAGMA                     = 101819,
    SPELL_MOLTEN_FISTS              = 101866
};

enum BaineEvents
{
    EVENT_THROW_TOTEM               = 1,
    EVENT_PULVERIZE,
    EVENT_CHECK_LAVA
};

enum BaineMisc
{
    // Destructible platforms of the Obsidian Dragonshrine
    GO_BAINE_PLATFORM_1             = 209670,
    GO_BAINE_PLATFORM_2             = 209693,
    GO_BAINE_PLATFORM_3             = 209694,
    GO_BAINE_PLATFORM_4             = 209695
};

// Below the top of the platforms Baine stands in the lava
constexpr float BaineLavaHeight = 129.932f;
constexpr float BaineEvadeDistance = 82.0f;

// 54431 - Echo of Baine
struct boss_echo_of_baine : public BossAI
{
    boss_echo_of_baine(Creature* creature) : BossAI(creature, BOSS_ECHO_OF_BAINE) { }

    void Reset() override
    {
        _Reset();
        RebuildPlatforms();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_THROW_TOTEM, 10s);
        events.ScheduleEvent(EVENT_PULVERIZE, 30s);
        events.ScheduleEvent(EVENT_CHECK_LAVA, 1s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MOLTEN_FISTS);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MOLTEN_FISTS);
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
                case EVENT_THROW_TOTEM:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    {
                        // Only one totem lies around at a time
                        summons.DespawnEntry(NPC_BAINES_TOTEM);
                        DoCast(target, SPELL_THROW_TOTEM);
                    }
                    events.Repeat(25s);
                    break;
                case EVENT_PULVERIZE:
                    // Target selection and the jump are done by spell_echo_of_baine_pulverize
                    DoCastAOE(SPELL_PULVERIZE);
                    events.Repeat(40s);
                    break;
                case EVENT_CHECK_LAVA:
                    CheckLava();
                    events.Repeat(1s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        if (me->GetDistance(me->GetHomePosition()) > BaineEvadeDistance)
            EnterEvadeMode(EvadeReason::Boundary);
    }

private:
    void CheckLava()
    {
        // Standing in the lava empowers Baine's axe
        if (me->GetPositionZ() < BaineLavaHeight)
        {
            if (!me->HasAura(SPELL_MOLTEN_AXE))
                DoCastSelf(SPELL_MOLTEN_AXE, true);
        }
        else
            me->RemoveAurasDueToSpell(SPELL_MOLTEN_AXE);

        // Players who touch the lava get Molten Fists
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && player->HasAura(SPELL_MAGMA) && !player->HasAura(SPELL_MOLTEN_FISTS))
                    player->CastSpell(player, SPELL_MOLTEN_FISTS, true);
    }

    void RebuildPlatforms()
    {
        for (uint32 entry : { GO_BAINE_PLATFORM_1, GO_BAINE_PLATFORM_2, GO_BAINE_PLATFORM_3, GO_BAINE_PLATFORM_4 })
        {
            std::list<GameObject*> platforms;
            me->GetGameObjectListWithEntryInGrid(platforms, entry, 100.0f);
            for (GameObject* platform : platforms)
                if (platform->GetDestructibleState() != GO_DESTRUCTIBLE_INTACT)
                    platform->SetDestructibleState(GO_DESTRUCTIBLE_REBUILDING, nullptr, true);
        }
    }
};

// 54434 - Baine's Totem (thrown, clickable)
struct npc_echo_of_baine_totem : public PassiveAI
{
    npc_echo_of_baine_totem(Creature* creature) : PassiveAI(creature), _used(false) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        if (_used)
            return;

        _used = true;

        // Throwing the totem back at Baine stuns him and increases the damage he takes
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* baine = instance->GetCreature(BOSS_ECHO_OF_BAINE))
                if (baine->IsAlive() && baine->IsInCombat())
                    clicker->CastSpell(baine->GetPosition(), SPELL_THROW_TOTEM_BACK, true);

        me->DespawnOrUnsummon();
    }

private:
    bool _used;
};

// 101625 - Pulverize
class spell_echo_of_baine_pulverize : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PULVERIZE_JUMP });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return target->GetTypeId() != TYPEID_PLAYER; });

        // Prefer a player out of melee range, he jumps onto him and smashes his platform
        std::list<WorldObject*> farTargets = targets;
        Unit* caster = GetCaster();
        farTargets.remove_if([caster](WorldObject const* target) { return caster->GetExactDist2d(target) <= 20.0f; });
        if (!farTargets.empty())
            targets.swap(farTargets);

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PULVERIZE_JUMP, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_echo_of_baine_pulverize::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_echo_of_baine_pulverize::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_boss_echo_of_baine()
{
    RegisterEndTimeCreatureAI(boss_echo_of_baine);
    RegisterEndTimeCreatureAI(npc_echo_of_baine_totem);
    RegisterSpellScript(spell_echo_of_baine_pulverize);
}
