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
#include "bastion_of_twilight.h"
#include "InstanceScript.h"
#include "PassiveAI.h"
#include "Player.h"

enum ChogallEventTexts
{
    SAY_HALFUS_INTRO = 0,
    SAY_HALFUS_DEAD  = 1
};

// 46965 - Cho'gall (voice above the Halfus Wyrmbreaker hall)
struct npc_bot_chogall : public NullCreatureAI
{
    npc_bot_chogall(Creature* creature) : NullCreatureAI(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TALK_HALFUS_WYRMBREAKER_INTRO:
                Talk(SAY_HALFUS_INTRO);
                break;
            case ACTION_TALK_HALFUS_WYRMBREAKER_DEAD:
                Talk(SAY_HALFUS_DEAD);
                break;
            default:
                break;
        }
    }
};

// 6437, 6442, 6625, 6626, 6627, 6444 - intro area triggers of the four wings
class at_bot_intro_event : public OnlyOnceAreaTriggerScript
{
public:
    at_bot_intro_event(char const* scriptName, uint32 dataType) : OnlyOnceAreaTriggerScript(scriptName), _dataType(dataType) { }

    bool TryHandleOnce(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (player->IsGameMaster())
            return false;

        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(_dataType, IN_PROGRESS);
        return true;
    }

private:
    uint32 _dataType;
};

void AddSC_bastion_of_twilight()
{
    RegisterBastionOfTwilightCreatureAI(npc_bot_chogall);
    new at_bot_intro_event("at_halfus_wyrmbreaker_intro", DATA_AT_HALFUS_WYRMBREAKER_INTRO);
    new at_bot_intro_event("at_theralion_and_valiona_intro", DATA_AT_THERALION_AND_VALIONA_INTRO);
    new at_bot_intro_event("at_ascendant_council_intro_1", DATA_AT_ASCENDANT_COUNCIL_INTRO_1);
    new at_bot_intro_event("at_ascendant_council_intro_2", DATA_AT_ASCENDANT_COUNCIL_INTRO_2);
    new at_bot_intro_event("at_ascendant_council_intro_3", DATA_AT_ASCENDANT_COUNCIL_INTRO_3);
    new at_bot_intro_event("at_chogall_intro", DATA_AT_CHOGALL_INTRO);
}
