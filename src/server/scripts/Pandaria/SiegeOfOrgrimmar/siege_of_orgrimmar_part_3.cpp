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

// Siege of Orgrimmar - The Underhold trash before Thok the Bloodthirsty

#include "ScriptMgr.h"
#include "siege_of_orgrimmar.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"

namespace
{
    enum SOOPart3Spells
    {
        // Enraged Mushan Beast
        SPELL_CRUSHING_SWIPE        = 148133,
        SPELL_LACERATING_BITE       = 148136,

        // Pterrordax
        SPELL_SCREECHING_HOWL       = 148029,

        // Kor'kron Jailer
        SPELL_JAILER_ENRAGE         = 145974
    };

    enum SOOPart3Events
    {
        EVENT_CRUSHING_SWIPE        = 1,
        EVENT_LACERATING_BITE,
        EVENT_SCREECHING_HOWL
    };

    constexpr float CRUSHING_SWIPE_RANGE = 20.0f;
}

// 73185 - Enraged Mushan Beast
// Its death, together with a Starved Yeti's, lets Thok the Bloodthirsty start his intro
struct npc_siege_of_orgrimmar_enraged_mushan_beast : public ScriptedAI
{
    explicit npc_siege_of_orgrimmar_enraged_mushan_beast(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_LACERATING_BITE, 5s, 8s);
        _events.ScheduleEvent(EVENT_CRUSHING_SWIPE, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_ENRAGED_MUSHAN_BEAST, DONE);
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
                case EVENT_LACERATING_BITE:
                    DoCastVictim(SPELL_LACERATING_BITE);
                    _events.Repeat(12s, 15s);
                    break;
                case EVENT_CRUSHING_SWIPE:
                    if (Unit* victim = me->GetVictim(); victim && me->IsWithinDistInMap(victim, CRUSHING_SWIPE_RANGE))
                    {
                        DoCastVictim(SPELL_CRUSHING_SWIPE);
                        _events.Repeat(15s, 25s);
                    }
                    else
                        _events.Repeat(1s);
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

// 73184 - Starved Yeti
// Its death, together with an Enraged Mushan Beast's, lets Thok the Bloodthirsty start his intro
struct npc_siege_of_orgrimmar_starved_yeti : public ScriptedAI
{
    explicit npc_siege_of_orgrimmar_starved_yeti(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_STARVED_YETTI, DONE);
    }
};

// 73223 - Pterrordax
struct npc_siege_of_orgrimmar_pterrordax : public ScriptedAI
{
    explicit npc_siege_of_orgrimmar_pterrordax(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SCREECHING_HOWL, 5s, 8s);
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
            if (eventId == EVENT_SCREECHING_HOWL)
            {
                DoCastVictim(SPELL_SCREECHING_HOWL);
                _events.Repeat(12s, 15s);
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 73195 - Kor'kron Jailer
struct npc_siege_of_orgrimmar_korkron_jailer : public ScriptedAI
{
    explicit npc_siege_of_orgrimmar_korkron_jailer(Creature* creature) : ScriptedAI(creature), _enraged(false) { }

    void Reset() override
    {
        _enraged = false;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_enraged || damage >= me->GetHealth() || !me->HealthBelowPctDamaged(30, damage))
            return;

        _enraged = true;
        DoCastSelf(SPELL_JAILER_ENRAGE, true);
    }

private:
    bool _enraged;
};

void AddSC_siege_of_orgrimmar_part_3()
{
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_enraged_mushan_beast);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_starved_yeti);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_pterrordax);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korkron_jailer);
}
