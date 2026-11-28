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
Name: dev_commandscript
%Complete: 100
Comment: Developer helpers for scripting and testing: run commands as a player, set a player's target,
         and an optional event trace (one JSON object per line) written through the normal log system
Category: commandscripts
EndScriptData */

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Config.h"
#include "Creature.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "RBAC.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include <algorithm>
#include <atomic>
#include <chrono>

using namespace Trinity::ChatCommands;

namespace
{
    // Both default to off; see "DEVELOPER TOOLS" in worldserver.conf.dist.
    std::atomic<bool> s_devCommandsEnabled{ false };
    std::atomic<bool> s_devTraceEnabled{ false };

    constexpr char const* TraceLogger = "dev.trace";

    std::string JsonEscape(std::string_view text)
    {
        std::string out;
        out.reserve(text.size() + 2);
        for (char c : text)
        {
            switch (c)
            {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20)
                        out += Trinity::StringFormat("\\u{:04x}", static_cast<unsigned char>(c));
                    else
                        out += c;
                    break;
            }
        }
        return out;
    }

    // Writes one trace line: {"ms":<unix ms>,"from":"..","player":"..","what":".."<extra>}
    // `extra` is either empty or a list of further JSON members starting with a comma.
    void Trace(std::string_view from, std::string_view player, std::string_view what, std::string const& extra = {})
    {
        if (!s_devTraceEnabled.load(std::memory_order_relaxed))
            return;

        int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        TC_LOG_INFO(TraceLogger, "{{\"ms\":{},\"from\":\"{}\",\"player\":\"{}\",\"what\":\"{}\"{}}}",
            ms, JsonEscape(from), JsonEscape(player), JsonEscape(what), extra);
    }

    bool Refuse(ChatHandler* handler, std::string_view message)
    {
        handler->SendSysMessage(message);
        handler->SetSentErrorMessage(true);
        return false;
    }

    // `.dev as` and `.dev target` act on another player's session, so they are only taken from the
    // server console (which already has full rights) and only when the operator turned them on.
    bool CheckConsoleTool(ChatHandler* handler)
    {
        if (handler->GetSession())
            return Refuse(handler, "This command can only be used from the server console.");
        if (!s_devCommandsEnabled.load(std::memory_order_relaxed))
            return Refuse(handler, "Developer commands are disabled (Dev.Commands.Enable = 0).");
        return true;
    }

    Player* FindPlayerOrFail(ChatHandler* handler, std::string name)
    {
        if (normalizePlayerName(name))
            if (Player* player = ObjectAccessor::FindPlayerByName(name))
                return player;

        Refuse(handler, Trinity::StringFormat("Player '{}' is not online.", name));
        return nullptr;
    }

    // Executes commands on behalf of a player's session and copies everything they print back to
    // the console. The player's own account permissions apply, not the console's.
    class RelayChatHandler : public ChatHandler
    {
    public:
        RelayChatHandler(WorldSession* session, ChatHandler* console) : ChatHandler(session), _console(console) { }

        void SendSysMessage(std::string_view str, bool /*escapeCharacters*/) override
        {
            while (!str.empty())
            {
                size_t newline = str.find('\n');
                _console->SendSysMessage(str.substr(0, newline));
                if (newline == std::string_view::npos)
                    break;
                str.remove_prefix(newline + 1);
            }
        }

    private:
        ChatHandler* _console;
    };
}

class dev_commandscript : public CommandScript
{
public:
    dev_commandscript() : CommandScript("dev_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable devCommandTable =
        {
            { "as",     HandleDevAsCommand,     rbac::RBAC_PERM_COMMAND_DEV_AS,     Console::Yes },
            { "target", HandleDevTargetCommand, rbac::RBAC_PERM_COMMAND_DEV_TARGET, Console::Yes },
            { "mark",   HandleDevMarkCommand,   rbac::RBAC_PERM_COMMAND_DEV_MARK,   Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "dev", devCommandTable },
        };
        return commandTable;
    }

    // .dev as <player> <command...>
    static bool HandleDevAsCommand(ChatHandler* handler, std::string name, Tail command)
    {
        if (!CheckConsoleTool(handler))
            return false;

        std::string_view text = command;
        while (!text.empty() && (text.front() == ' ' || text.front() == '.'))
            text.remove_prefix(1);
        if (text.empty())
            return Refuse(handler, "Usage: .dev as <player> <command>");
        if (text.substr(0, 3) == "dev" && (text.size() == 3 || text[3] == ' '))
            return Refuse(handler, "Developer commands cannot be run through .dev as.");

        Player* player = FindPlayerOrFail(handler, name);
        if (!player)
            return false;

        // The command may log the player out, so nothing below may touch `player`.
        std::string const playerName = player->GetName();
        std::string const playerGuid = player->GetGUID().ToString();
        TC_LOG_INFO("commands.gm", "Console ran '{}' as player {} ({})", text, playerName, playerGuid);

        RelayChatHandler relay(player->GetSession(), handler);
        bool ok = relay._ParseCommands(text) && !relay.HasSentErrorMessage();

        Trace("console", playerName, "command", Trinity::StringFormat(",\"text\":\"{}\",\"ok\":{}", JsonEscape(text), ok));
        handler->PSendSysMessage("[%s] %s", playerName.c_str(), ok ? "done" : "failed");
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    // .dev target <player> spawn <spawnId> | nearest <entry> [range] | none
    static bool HandleDevTargetCommand(ChatHandler* handler, std::string name, std::string mode, Optional<uint64> value, Optional<float> range)
    {
        if (!CheckConsoleTool(handler))
            return false;

        Player* player = FindPlayerOrFail(handler, name);
        if (!player)
            return false;

        if (mode == "none")
        {
            player->SetSelection(ObjectGuid::Empty);
            handler->PSendSysMessage("%s now has no target.", player->GetName().c_str());
            return true;
        }

        Creature* creature = nullptr;
        if (mode == "spawn" && value)
            creature = player->GetMap()->GetCreatureBySpawnId(*value);
        else if (mode == "nearest" && value)
            creature = player->FindNearestCreature(uint32(*value), std::clamp(range.value_or(50.0f), 1.0f, 250.0f), true);
        else
            return Refuse(handler, "Usage: .dev target <player> spawn <spawnId> | nearest <entry> [range] | none");

        if (!creature)
            return Refuse(handler, "No matching creature found.");

        player->SetSelection(creature->GetGUID());
        handler->PSendSysMessage("%s now targets %s (%s).", player->GetName().c_str(), creature->GetName().c_str(),
            creature->GetGUID().ToString().c_str());
        return true;
    }

    // .dev mark <text> - drops a marker line into the trace, from the console or from in game
    static bool HandleDevMarkCommand(ChatHandler* handler, Tail text)
    {
        if (!s_devTraceEnabled.load(std::memory_order_relaxed))
            return Refuse(handler, "The developer trace is disabled (Dev.Trace.Enable = 0).");

        Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        Trace(player ? "game" : "console", player ? std::string_view(player->GetName()) : std::string_view(), "mark",
            Trinity::StringFormat(",\"text\":\"{}\"", JsonEscape(text)));
        handler->SendSysMessage("Marker written.");
        return true;
    }
};

// Records what players do while the trace is on. Runs on map threads; the log system is thread-safe
// and every hook only reads its own player.
class dev_trace_playerscript : public PlayerScript
{
public:
    dev_trace_playerscript() : PlayerScript("dev_trace_playerscript", {
        PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LOGOUT, PLAYERHOOK_ON_UPDATE_ZONE, PLAYERHOOK_ON_QUEST_STATUS_CHANGE,
        PLAYERHOOK_ON_SPELL_CAST, PLAYERHOOK_ON_MOVIE_COMPLETE, PLAYERHOOK_ON_PLAYER_KILLED_BY_CREATURE, PLAYERHOOK_ON_PLAYER_REPOP }) { }

    void OnLogin(Player* player, bool firstLogin) override
    {
        Trace("server", player->GetName(), "login", Trinity::StringFormat(",\"first\":{}", firstLogin));
    }

    void OnLogout(Player* player) override
    {
        Trace("server", player->GetName(), "logout");
    }

    void OnUpdateZone(Player* player, uint32 newZone, uint32 newArea) override
    {
        Trace("server", player->GetName(), "zone", Trinity::StringFormat(",\"zone\":{},\"area\":{},\"map\":{}", newZone, newArea, player->GetMapId()));
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        Trace("server", player->GetName(), "quest", Trinity::StringFormat(",\"quest\":{},\"status\":{}", questId, uint32(player->GetQuestStatus(questId))));
    }

    void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
    {
        Trace("server", player->GetName(), "cast", Trinity::StringFormat(",\"spell\":{}", spell->GetSpellInfo()->Id));
    }

    void OnMovieComplete(Player* player, uint32 movieId) override
    {
        Trace("server", player->GetName(), "movie", Trinity::StringFormat(",\"movie\":{}", movieId));
    }

    void OnPlayerKilledByCreature(Creature* killer, Player* killed) override
    {
        Trace("server", killed->GetName(), "death", Trinity::StringFormat(",\"killer\":{}", killer ? killer->GetEntry() : 0));
    }

    void OnPlayerRepop(Player* player) override
    {
        Trace("server", player->GetName(), "release");
    }
};

class dev_tools_worldscript : public WorldScript
{
public:
    dev_tools_worldscript() : WorldScript("dev_tools_worldscript", { WORLDHOOK_ON_CONFIG_LOAD }) { }

    void OnConfigLoad(bool /*reload*/) override
    {
        s_devCommandsEnabled = sConfigMgr->GetBoolDefault("Dev.Commands.Enable", false);
        s_devTraceEnabled = sConfigMgr->GetBoolDefault("Dev.Trace.Enable", false);
    }
};

void AddSC_dev_commandscript()
{
    new dev_commandscript();
    new dev_trace_playerscript();
    new dev_tools_worldscript();
}
