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

/*
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "npc_pet_monk_".
 */

#include "ScriptMgr.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PetAI.h"
#include "SpellHistory.h"

enum MonkPetSpells
{
    SPELL_MONK_BLACK_OX_STATUE_THREAT           = 163177,
    SPELL_MONK_NIUZAO_PROVOKE                   = 196727,
    SPELL_MONK_NIUZAO_STOMP                     = 227291,
    SPELL_MONK_XUEN_TIGER_LIGHTNING_DRIVER      = 123999
};

// 61146 - Black Ox Statue
// "pulsing threat to all enemies within $163178A1 yards": 163177 is the statue's own aura that fires that pulse
// (163178) every second. Nothing in the client data puts it on the statue.
struct npc_pet_monk_black_ox_statue : public PassiveAI
{
    npc_pet_monk_black_ox_statue(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_MONK_BLACK_OX_STATUE_THREAT, TRIGGERED_FULL_MASK);
    }
};

// 73967 - Niuzao
// "Niuzao attacks your primary target and taunts it. He also frequently Stomps, damaging all nearby enemies."
// Both abilities are cast as often as their own cooldowns in the client data allow (5 sec each); Provoke only on a
// victim that does not carry it.
struct npc_pet_monk_niuzao : public PetAI
{
    npc_pet_monk_niuzao(Creature* creature) : PetAI(creature) { }

    void IsSummonedBy(WorldObject* summonerWO) override
    {
        Unit* summoner = summonerWO->ToUnit();
        if (!summoner)
            return;

        if (Unit* target = ObjectAccessor::GetUnit(*me, summoner->GetTarget()))
            if (me->IsValidAttackTarget(target))
                AttackStart(target);
    }

    void UpdateAI(uint32 diff) override
    {
        PetAI::UpdateAI(diff);

        Unit* victim = me->GetVictim();
        if (!victim || !me->IsAlive() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (!victim->HasAura(SPELL_MONK_NIUZAO_PROVOKE, me->GetGUID()) && !me->GetSpellHistory()->HasCooldown(SPELL_MONK_NIUZAO_PROVOKE))
            DoCast(victim, SPELL_MONK_NIUZAO_PROVOKE);
        else if (me->IsWithinMeleeRange(victim) && !me->GetSpellHistory()->HasCooldown(SPELL_MONK_NIUZAO_STOMP))
            DoCastSelf(SPELL_MONK_NIUZAO_STOMP);
    }
};

// 63508 - Xuen
// "Xuen attacks your primary target, and strikes 3 enemies within $123996A1 yards every $123999t1 sec with Tiger
// Lightning": 123999 is the driver aura that fires 123996.
struct npc_pet_monk_xuen : public PetAI
{
    npc_pet_monk_xuen(Creature* creature) : PetAI(creature) { }

    void IsSummonedBy(WorldObject* summonerWO) override
    {
        DoCastSelf(SPELL_MONK_XUEN_TIGER_LIGHTNING_DRIVER, TRIGGERED_FULL_MASK);

        Unit* summoner = summonerWO->ToUnit();
        if (!summoner)
            return;

        if (Unit* target = ObjectAccessor::GetUnit(*me, summoner->GetTarget()))
            if (me->IsValidAttackTarget(target))
                AttackStart(target);
    }
};

void AddSC_monk_pet_scripts()
{
    RegisterCreatureAI(npc_pet_monk_black_ox_statue);
    RegisterCreatureAI(npc_pet_monk_niuzao);
    RegisterCreatureAI(npc_pet_monk_xuen);
}
