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
 * Townlong Steppes (zone 5842, map 870): quest scripts. See pandaria_zone_helpers.h for the partitioning rules every
 * script here follows.
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "pandaria_zone_helpers.h"

namespace Scripts::Pandaria::TownlongSteppes
{
static constexpr uint32 QuestTheSearchForRestlessLeng = 31688;
static constexpr uint32 NpcRestlessLeng = 65586;

// 65586 - Restless Leng (The Search for Restless Leng: "Find Restless Leng")
struct npc_restless_leng : public Zones::PandariaProximityCreditAI
{
    npc_restless_leng(Creature* creature) : PandariaProximityCreditAI(creature, 20.0f, { QuestTheSearchForRestlessLeng }, NpcRestlessLeng) { }
};
}

void AddSC_zone_townlong_steppes()
{
    using namespace Scripts::Pandaria::TownlongSteppes;

    RegisterCreatureAI(npc_restless_leng);
}
