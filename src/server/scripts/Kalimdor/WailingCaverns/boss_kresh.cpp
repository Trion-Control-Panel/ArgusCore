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
 * Kresh is the only Wailing Caverns boss without an AI in the 7.3.5 world data (the Fanglords, Skum, Verdan and Mutanus
 * run SmartAI). Since Cataclysm he bites the tank's armor with Crushing Bite.
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "wailing_caverns.h"

enum KreshSpells
{
    SPELL_CRUSHING_BITE     = 80362
};

enum KreshEvents
{
    EVENT_CRUSHING_BITE     = 1
};

struct boss_kresh : public BossAI
{
    boss_kresh(Creature* creature) : BossAI(creature, BOSS_KRESH) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        events.ScheduleEvent(EVENT_CRUSHING_BITE, 6s);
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
                case EVENT_CRUSHING_BITE:
                    DoCastVictim(SPELL_CRUSHING_BITE);
                    events.Repeat(16s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

void AddSC_boss_kresh()
{
    RegisterCreatureAIWithFactory(boss_kresh, GetWailingCavernsAI);
}
