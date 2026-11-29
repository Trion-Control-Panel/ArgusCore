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
#include "shadopan_monastery.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"

enum ShaOfViolenceSpells
{
    SPELL_SMOKE_BLADES              = 106826,
    SPELL_SHA_SPIKE                 = 106871,
    SPELL_DISORIENTING_SMASH        = 106872,
    SPELL_ENRAGE                    = 130196
};

enum ShaOfViolenceEvents
{
    EVENT_SMOKE_BLADES              = 1,
    EVENT_SHA_SPIKE,
    EVENT_DISORIENTING_SMASH
};

// 56719 - Sha of Violence
struct boss_sha_of_violence : public BossAI
{
    boss_sha_of_violence(Creature* creature) : BossAI(creature, BOSS_SHA_OF_VIOLENCE), _enraged(false) { }

    void Reset() override
    {
        _Reset();
        _enraged = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_SMOKE_BLADES, 25s, 35s);
        events.ScheduleEvent(EVENT_SHA_SPIKE, 10s, 20s);
        events.ScheduleEvent(EVENT_DISORIENTING_SMASH, 20s, 30s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_enraged || !me->HealthBelowPctDamaged(20, damage))
            return;

        _enraged = true;
        DoCastSelf(SPELL_ENRAGE, true);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SMOKE_BLADES:
                DoCastSelf(SPELL_SMOKE_BLADES);
                events.Repeat(25s, 35s);
                break;
            case EVENT_SHA_SPIKE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_SHA_SPIKE);
                events.Repeat(10s, 20s);
                break;
            case EVENT_DISORIENTING_SMASH:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_DISORIENTING_SMASH);
                events.Repeat(20s, 30s);
                break;
            default:
                break;
        }
    }

private:
    bool _enraged;
};

void AddSC_boss_sha_of_violence()
{
    RegisterShadopanMonasteryCreatureAI(boss_sha_of_violence);
}
