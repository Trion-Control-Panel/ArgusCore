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
#include "siege_of_niuzao_temple.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

enum SNTTrashSpells
{
    SPELL_MALLEABLE_RESIN           = 121421,
    SPELL_RESIN_WEAVING             = 121114,
    SPELL_ENCASED_IN_RESIN          = 121116,
    SPELL_RESIN_SHELL               = 120946,
    SPELL_RESIDUE                   = 120938
};

enum SNTTrashEvents
{
    EVENT_MALLEABLE_RESIN           = 1,
    EVENT_RESIDUE,
    EVENT_RESIN_WEAVING,
    EVENT_RESIN_SHELL
};

// Shared shape of the three resin trash mobs: a few timed casts on the current victim
struct npc_sikthik_resin_trash : public ScriptedAI
{
    npc_sikthik_resin_trash(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        ScheduleEvents();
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
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ScheduleEvents() = 0;
    virtual void ExecuteEvent(uint32 eventId) = 0;

    EventMap _events;
};

// 61928 - Sik'thik Guardian
struct npc_sikthik_guardian : public npc_sikthik_resin_trash
{
    npc_sikthik_guardian(Creature* creature) : npc_sikthik_resin_trash(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_MALLEABLE_RESIN, 5s, 8s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_MALLEABLE_RESIN)
            return;

        DoCastVictim(SPELL_MALLEABLE_RESIN, true);
        _events.ScheduleEvent(EVENT_MALLEABLE_RESIN, 8s, 12s);
    }
};

// 61910 - Resin Flake
struct npc_resin_flake : public npc_sikthik_resin_trash
{
    npc_resin_flake(Creature* creature) : npc_sikthik_resin_trash(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_RESIDUE, 5s, 7s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_RESIDUE)
            return;

        DoCastSelf(SPELL_RESIDUE, true);
        _events.ScheduleEvent(EVENT_RESIDUE, 5s, 7s);
    }
};

// 61929 - Sik'thik Amber-Weaver
struct npc_sikthik_amber_weaver : public npc_sikthik_resin_trash
{
    npc_sikthik_amber_weaver(Creature* creature) : npc_sikthik_resin_trash(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_RESIN_WEAVING, 10s, 12s);
        _events.ScheduleEvent(EVENT_RESIN_SHELL, 8s, 15s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_RESIN_WEAVING:
                DoCastVictim(SPELL_RESIN_WEAVING, true);
                _events.ScheduleEvent(EVENT_RESIN_WEAVING, 10s, 12s);
                break;
            case EVENT_RESIN_SHELL:
                // Only once per fight
                DoCastVictim(SPELL_RESIN_SHELL, true);
                break;
            default:
                break;
        }
    }
};

// 121114 - Resin Weaving: a victim who lets it run its full course is encased in resin
class spell_sikthik_resin_weaving : public AuraScript
{
    PrepareAuraScript(spell_sikthik_resin_weaving);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ENCASED_IN_RESIN });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_ENCASED_IN_RESIN, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sikthik_resin_weaving::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_siege_of_niuzao_temple()
{
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_sikthik_guardian);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_resin_flake);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_sikthik_amber_weaver);
    RegisterSpellScript(spell_sikthik_resin_weaving);
}
