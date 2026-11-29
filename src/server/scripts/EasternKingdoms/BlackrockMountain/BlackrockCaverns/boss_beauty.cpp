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
#include "blackrock_caverns.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"

enum Sounds
{
    SOUND_AGGRO                    = 18559,
    SOUND_DEATH                    = 18563
};

enum Spells
{
    SPELL_TERRIFYING_ROAR          = 76028,
    SPELL_BERSERKER_CHARGE         = 76030,
    SPELL_MAGMA_SPIT               = 76031,
    SPELL_FLAMEBREAK               = 76032,

    // Magma Spit splash when the debuff ends
    SPELL_MAGMA_SPIT_MISSILE_1     = 76058,
    SPELL_MAGMA_SPIT_MISSILE_2     = 76072,
    SPELL_MAGMA_SPIT_MISSILE_3     = 76074,
    SPELL_MAGMA_SPIT_MISSILE_4     = 76076
};

enum Events
{
    EVENT_TERRIFYING_ROAR          = 1,
    EVENT_BERSERKER_CHARGE         = 2,
    EVENT_MAGMA_SPIT               = 3,
    EVENT_FLAMEBREAK               = 4
};

uint32 const BeautyPups[] = { NPC_LUCKY, NPC_SPOT, NPC_BUSTER };

struct boss_beauty : public BossAI
{
    boss_beauty(Creature* creature) : BossAI(creature, DATA_BEAUTY) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoPlaySoundToSet(me, SOUND_AGGRO);

        events.ScheduleEvent(EVENT_MAGMA_SPIT, 10s);
        events.ScheduleEvent(EVENT_BERSERKER_CHARGE, 15s);
        events.ScheduleEvent(EVENT_FLAMEBREAK, 21s);
        events.ScheduleEvent(EVENT_TERRIFYING_ROAR, 36s);

        // Her pups (spawned by the world database) join the fight; Runty does not
        for (uint32 entry : BeautyPups)
        {
            std::list<Creature*> pups;
            me->GetCreatureListWithEntryInGrid(pups, entry, 40.0f);
            for (Creature* pup : pups)
                if (pup->IsAlive() && !pup->IsInCombat() && pup->IsAIEnabled())
                    pup->AI()->DoZoneInCombat();
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MAGMA_SPIT);
        DoPlaySoundToSet(me, SOUND_DEATH);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MAGMA_SPIT);
        BossAI::EnterEvadeMode(why);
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
                case EVENT_MAGMA_SPIT:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, true, -SPELL_MAGMA_SPIT))
                        DoCast(target, SPELL_MAGMA_SPIT);
                    events.Repeat(7s, 9s);
                    break;
                case EVENT_BERSERKER_CHARGE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 100.0f, true))
                        DoCast(target, SPELL_BERSERKER_CHARGE);
                    events.Repeat(15s, 21s);
                    break;
                case EVENT_FLAMEBREAK:
                    DoCastAOE(SPELL_FLAMEBREAK);
                    events.Repeat(15s, 21s);
                    break;
                case EVENT_TERRIFYING_ROAR:
                    DoCastAOE(SPELL_TERRIFYING_ROAR);
                    events.Repeat(31s, 33s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 76031 - Magma Spit: when the debuff ends, magma splashes around the player
class spell_beauty_magma_spit : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGMA_SPIT_MISSILE_1, SPELL_MAGMA_SPIT_MISSILE_2, SPELL_MAGMA_SPIT_MISSILE_3, SPELL_MAGMA_SPIT_MISSILE_4 });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Only a debuff that runs out splashes, not one removed by Beauty's death or evade
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        if (!target->IsAlive())
            return;

        target->CastSpell(target, SPELL_MAGMA_SPIT_MISSILE_1, true);
        target->CastSpell(target, SPELL_MAGMA_SPIT_MISSILE_2, true);
        target->CastSpell(target, SPELL_MAGMA_SPIT_MISSILE_3, true);
        target->CastSpell(target, SPELL_MAGMA_SPIT_MISSILE_4, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_beauty_magma_spit::AfterRemove, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_beauty()
{
    RegisterBlackrockCavernsCreatureAI(boss_beauty);
    RegisterSpellScript(spell_beauty_magma_spit);
}
