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
#include "mogu_shan_palace.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include <array>

enum GekkanSpells
{
    SPELL_RECKLESS_INSPIRATION      = 118988,   // on an ally
    SPELL_RECKLESS_INSPIRATION_SELF = 129262,   // same buff, self-targeted
    SPELL_SHANK                     = 118963,
    SPELL_IRON_PROTECTOR            = 118958,
    SPELL_CLEANSING_FLAME           = 118940,
    SPELL_FIRE_BOLT                 = 118936,
    SPELL_HEX_OF_LETHARGY           = 118903,
    SPELL_DARK_BOLT                 = 118917
};

enum GekkanEvents
{
    EVENT_RECKLESS_INSPIRATION      = 1,
    EVENT_SHANK,
    EVENT_IRON_PROTECTOR,
    EVENT_CLEANSING_FLAME,
    EVENT_FIRE_BOLT,
    EVENT_HEX_OF_LETHARGY,
    EVENT_DARK_BOLT
};

enum GekkanTexts
{
    SAY_INTRO                       = 0,
    SAY_KILL                        = 1,
    SAY_INSPIRATION                 = 2,
    SAY_AGGRO                       = 3,
    SAY_DEATH                       = 4
};

static constexpr std::array<uint32, 4> GekkanEntourage = { DATA_GLINTROK_IRONHIDE, DATA_GLINTROK_SKULKER, DATA_GLINTROK_ORACLE, DATA_GLINTROK_HEXXER };

// Gekkan and his four guards always fight together
static void EngageGekkanGroup(InstanceScript* instance, Unit* who)
{
    if (!instance || !who)
        return;

    auto engage = [who](Creature* creature)
    {
        if (creature && creature->IsAlive() && creature->IsAIEnabled() && !creature->IsEngaged())
            creature->AI()->AttackStart(who);
    };

    engage(instance->GetCreature(BOSS_GEKKAN));
    for (uint32 data : GekkanEntourage)
        engage(instance->GetCreature(data));
}

// 61243 - Gekkan
struct boss_gekkan : public BossAI
{
    boss_gekkan(Creature* creature) : BossAI(creature, BOSS_GEKKAN) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        EngageGekkanGroup(instance, who);
        events.ScheduleEvent(EVENT_RECKLESS_INSPIRATION, 3s);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);

        // With his last breath Gekkan inspires every guard still standing
        for (Creature* guard : GetAliveEntourage())
            DoCast(guard, SPELL_RECKLESS_INSPIRATION, true);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_ENTOURAGE_DIED || !me->IsEngaged())
            return;

        DoCastSelf(SPELL_RECKLESS_INSPIRATION_SELF, true);
        Talk(SAY_INSPIRATION);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_RECKLESS_INSPIRATION)
            return;

        std::vector<Creature*> guards = GetAliveEntourage();
        if (!guards.empty())
        {
            DoCast(Trinity::Containers::SelectRandomContainerElement(guards), SPELL_RECKLESS_INSPIRATION);
            Talk(SAY_INSPIRATION);
        }

        events.ScheduleEvent(EVENT_RECKLESS_INSPIRATION, 5s);
    }

private:
    std::vector<Creature*> GetAliveEntourage() const
    {
        std::vector<Creature*> guards;
        for (uint32 data : GekkanEntourage)
            if (Creature* guard = instance->GetCreature(data))
                if (guard->IsAlive())
                    guards.push_back(guard);
        return guards;
    }
};

// Base for the four guards: pull Gekkan and the others when engaged
struct npc_glintrok_guard : public ScriptedAI
{
    npc_glintrok_guard(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* who) override
    {
        EngageGekkanGroup(_instance, who);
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

    InstanceScript* _instance;
    EventMap _events;
};

// 61338 - Glintrok Skulker
struct npc_glintrok_skulker : public npc_glintrok_guard
{
    npc_glintrok_skulker(Creature* creature) : npc_glintrok_guard(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_SHANK, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_SHANK)
            return;

        DoCastVictim(SPELL_SHANK);
        _events.ScheduleEvent(EVENT_SHANK, 7s);
    }
};

// 61337 - Glintrok Ironhide
struct npc_glintrok_ironhide : public npc_glintrok_guard
{
    npc_glintrok_ironhide(Creature* creature) : npc_glintrok_guard(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_IRON_PROTECTOR, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_IRON_PROTECTOR)
            return;

        DoCastSelf(SPELL_IRON_PROTECTOR);
        _events.ScheduleEvent(EVENT_IRON_PROTECTOR, 15s);
    }
};

// 61339 - Glintrok Oracle
struct npc_glintrok_oracle : public npc_glintrok_guard
{
    npc_glintrok_oracle(Creature* creature) : npc_glintrok_guard(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_CLEANSING_FLAME, 2s);
        _events.ScheduleEvent(EVENT_FIRE_BOLT, 4s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CLEANSING_FLAME:
                DoCastSelf(SPELL_CLEANSING_FLAME);
                _events.ScheduleEvent(EVENT_CLEANSING_FLAME, 25s);
                break;
            case EVENT_FIRE_BOLT:
                DoCastVictim(SPELL_FIRE_BOLT);
                _events.ScheduleEvent(EVENT_FIRE_BOLT, 7s);
                break;
            default:
                break;
        }
    }
};

// 61340 - Glintrok Hexxer
struct npc_glintrok_hexxer : public npc_glintrok_guard
{
    npc_glintrok_hexxer(Creature* creature) : npc_glintrok_guard(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_HEX_OF_LETHARGY, 2s);
        _events.ScheduleEvent(EVENT_DARK_BOLT, 4s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_HEX_OF_LETHARGY:
                DoCastVictim(SPELL_HEX_OF_LETHARGY);
                _events.ScheduleEvent(EVENT_HEX_OF_LETHARGY, 20s);
                break;
            case EVENT_DARK_BOLT:
                DoCastVictim(SPELL_DARK_BOLT);
                _events.ScheduleEvent(EVENT_DARK_BOLT, 5s);
                break;
            default:
                break;
        }
    }
};

void AddSC_boss_gekkan()
{
    RegisterMogushanPalaceCreatureAI(boss_gekkan);
    RegisterMogushanPalaceCreatureAI(npc_glintrok_skulker);
    RegisterMogushanPalaceCreatureAI(npc_glintrok_ironhide);
    RegisterMogushanPalaceCreatureAI(npc_glintrok_oracle);
    RegisterMogushanPalaceCreatureAI(npc_glintrok_hexxer);
}
