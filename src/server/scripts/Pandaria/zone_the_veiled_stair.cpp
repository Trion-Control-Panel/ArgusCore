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
 * The Veiled Stair (zone 6006, map 870): quest scripts. The quest hook runs from a packet handler, which never overlaps
 * a map update, so it acts on the player directly.
 */

#include "ScriptMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"

namespace Scripts::Pandaria::TheVeiledStair
{
static constexpr uint32 QuestALegendInTheMaking = 31454;
static constexpr uint32 NpcKillCreditDrinkWithWrathion = 64649;
static constexpr uint32 ScenePackageTavernIntroAlliance = 208; // "Legendary 5.0 - Chapter 01 - Tavern Intro - Ally"
static constexpr uint32 ScenePackageTavernIntroHorde = 234;    // "Legendary 5.0 - Chapter 01 - Tavern Intro - Horde"

// 64616 - Wrathion (A Legend in the Making: the drink shared with Wrathion is his tavern scene)
struct npc_wrathion_veiled_stair : public ScriptedAI
{
    npc_wrathion_veiled_stair(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestALegendInTheMaking)
            return;

        player->GetSceneMgr().PlaySceneByPackageId(player->GetTeam() == ALLIANCE ? ScenePackageTavernIntroAlliance : ScenePackageTavernIntroHorde,
            SceneFlag::None);
        player->KilledMonsterCredit(NpcKillCreditDrinkWithWrathion);
    }
};
}

void AddSC_zone_the_veiled_stair()
{
    using namespace Scripts::Pandaria::TheVeiledStair;

    RegisterCreatureAI(npc_wrathion_veiled_stair);
}
