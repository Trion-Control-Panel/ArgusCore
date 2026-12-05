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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "trial_of_valor.h"

// The two halves of Helheim are far apart on the map. Sky Jump drops the raid above the first one; walking into the
// mist at its shore brings a player to Guarm's shore, and the same on the way back.
// Positions are the WorldSafeLocs "Helheim Raid - Helheim Target" (5827) and "Helheim Raid - Helheim Exit" (5828).
Position const HelheimTargetPosition = { 340.863f, 355.214f, 30.4864f, 1.10696f };   // 63.4239 degrees
Position const HelheimExitPosition   = { 3633.73f, 5581.62f, 0.492938f, 2.31384f };  // 132.573 degrees

template<Position const& Destination>
struct at_tov_helheim_teleport : AreaTriggerAI
{
    at_tov_helheim_teleport(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Player* player = unit->ToPlayer();
        if (!player || player->IsInCombat())
            return;

        player->NearTeleportTo(Destination);
    }
};

void AddSC_trial_of_valor()
{
    new GenericAreaTriggerEntityScript<at_tov_helheim_teleport<HelheimTargetPosition>>("at_tov_helheim_target");
    new GenericAreaTriggerEntityScript<at_tov_helheim_teleport<HelheimExitPosition>>("at_tov_helheim_exit");
}
