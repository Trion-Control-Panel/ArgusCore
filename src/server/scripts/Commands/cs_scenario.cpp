/*
 * This file is part of the ArgusCore Project. See AUTHORS file for Copyright information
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

/* ScriptData
Name: scenario_commandscript
%Complete: 100
Comment: GM commands to inspect a scenario and drive it through its game-event steps
Category: commandscripts
EndScriptData */

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "CriteriaHandler.h"
#include "DB2Stores.h"
#include "GameEventSender.h"
#include "Player.h"
#include "RBAC.h"
#include "Scenario.h"
#include <algorithm>
#include <vector>

using namespace Trinity::ChatCommands;

namespace
{
    // Upper bounds so a broken step cannot keep the world thread busy.
    constexpr uint32 MaxEventRepeat = 100;
    constexpr uint32 MaxAdvanceRounds = 50;

    struct StepEvent
    {
        uint32 CriteriaId;
        uint32 EventId;
        uint32 Amount;
    };

    // All game-event criteria below the step's criteria tree. Other criteria types
    // (kills, area triggers, ...) cannot be satisfied by firing events, so they are left out.
    std::vector<StepEvent> GetStepEvents(ScenarioStepEntry const* step)
    {
        std::vector<StepEvent> events;
        CriteriaTree const* tree = sCriteriaMgr->GetCriteriaTree(step->Criteriatreeid);
        if (!tree)
            return events;

        CriteriaMgr::WalkCriteriaTree(tree, [&events](CriteriaTree const* node)
        {
            if (!node->Criteria)
                return;

            CriteriaType type = CriteriaType(node->Criteria->Entry->Type);
            if (type != CriteriaType::AnyoneTriggerGameEventScenario && type != CriteriaType::PlayerTriggerGameEvent)
                return;

            int32 eventId = node->Criteria->Entry->Asset.EventID;
            if (eventId <= 0)
                return;

            events.push_back({ node->Criteria->ID, uint32(eventId), uint32(std::max<int64>(node->Entry->Amount, 1)) });
        });
        return events;
    }

    char const* StepStateName(ScenarioStepState state)
    {
        switch (state)
        {
            case SCENARIO_STEP_NOT_STARTED: return "not started";
            case SCENARIO_STEP_IN_PROGRESS: return "in progress";
            case SCENARIO_STEP_DONE:        return "done";
            default:                        return "invalid";
        }
    }

    Scenario* GetScenarioOrFail(ChatHandler* handler)
    {
        Scenario* scenario = handler->GetPlayer()->GetScenario();
        if (!scenario)
        {
            handler->SendSysMessage("You are not in a scenario.");
            handler->SetSentErrorMessage(true);
        }
        return scenario;
    }
}

class scenario_commandscript : public CommandScript
{
public:
    scenario_commandscript() : CommandScript("scenario_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable scenarioCommandTable =
        {
            { "info",    HandleScenarioInfoCommand,    rbac::RBAC_PERM_COMMAND_SCENARIO_INFO,    Console::No },
            { "event",   HandleScenarioEventCommand,   rbac::RBAC_PERM_COMMAND_SCENARIO_EVENT,   Console::No },
            { "advance", HandleScenarioAdvanceCommand, rbac::RBAC_PERM_COMMAND_SCENARIO_ADVANCE, Console::No },
        };
        static ChatCommandTable commandTable =
        {
            { "scenario", scenarioCommandTable },
        };
        return commandTable;
    }

    static bool HandleScenarioInfoCommand(ChatHandler* handler)
    {
        Scenario* scenario = GetScenarioOrFail(handler);
        if (!scenario)
            return false;

        LocaleConstant locale = handler->GetSessionDbcLocale();
        ScenarioEntry const* entry = scenario->GetEntry();
        handler->PSendSysMessage("Scenario %u: %s", entry ? entry->ID : 0, entry ? entry->Name[locale] : "<unknown>");

        ScenarioStepEntry const* step = scenario->GetStep();
        if (!step)
        {
            handler->SendSysMessage("No step is active (the scenario is finished or was never started).");
            return true;
        }

        handler->PSendSysMessage("Step %u (order %u): %s - %s", step->ID, uint32(step->OrderIndex), step->Title[locale],
            StepStateName(scenario->GetStepState(step)));

        std::vector<StepEvent> events = GetStepEvents(step);
        if (events.empty())
        {
            handler->SendSysMessage("This step has no game-event criteria; .scenario advance cannot complete it.");
            return true;
        }

        for (StepEvent const& event : events)
            handler->PSendSysMessage("  criteria %u: game event %u x%u", event.CriteriaId, event.EventId, event.Amount);
        return true;
    }

    static bool HandleScenarioEventCommand(ChatHandler* handler, uint32 eventId, Optional<uint32> repeat)
    {
        if (!GetScenarioOrFail(handler))
            return false;

        Player* player = handler->GetPlayer();
        uint32 times = std::clamp<uint32>(repeat.value_or(1), 1, MaxEventRepeat);
        for (uint32 i = 0; i < times; ++i)
            GameEvents::Trigger(eventId, player, nullptr);

        handler->PSendSysMessage("Game event %u fired %u time(s).", eventId, times);
        return true;
    }

    static bool HandleScenarioAdvanceCommand(ChatHandler* handler)
    {
        Scenario* scenario = GetScenarioOrFail(handler);
        if (!scenario)
            return false;

        ScenarioStepEntry const* step = scenario->GetStep();
        if (!step)
        {
            handler->SendSysMessage("No step is active.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::vector<StepEvent> events = GetStepEvents(step);
        if (events.empty())
        {
            handler->PSendSysMessage("Step %u has no game-event criteria; finish it in game instead.", step->ID);
            handler->SetSentErrorMessage(true);
            return false;
        }

        // A plain step needs each event Amount times. A step drawn as a progress bar weighs its
        // criteria instead, so one round may not be enough; keep going until the step changes.
        Player* player = handler->GetPlayer();
        uint32 rounds = 0;
        while (scenario->GetStep() == step && rounds < MaxAdvanceRounds)
        {
            ++rounds;
            for (StepEvent const& event : events)
            {
                for (uint32 i = 0; i < std::min(event.Amount, MaxEventRepeat) && scenario->GetStep() == step; ++i)
                    GameEvents::Trigger(event.EventId, player, nullptr);
            }
        }

        if (scenario->GetStep() == step)
        {
            handler->PSendSysMessage("Step %u is still active after %u round(s); it needs more than game events.", step->ID, rounds);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Step %u (%s) completed.", step->ID, step->Title[handler->GetSessionDbcLocale()]);
        return true;
    }
};

void AddSC_scenario_commandscript()
{
    new scenario_commandscript();
}
