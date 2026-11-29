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
#include "mogu_shan_vault.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum GarajalSpells
{
    // Gara'jal
    SPELL_BANISHMENT                = 116272,
    SPELL_SOUL_SEVER_SUICIDE        = 116278,   // Banished target dies after 30s unless every Severer of Souls is dead
    SPELL_SOUL_SEVER_DAMAGE         = 117337,
    SPELL_TAP_THE_SPIRIT_WORLD      = 117002,   // Cosmetic channel while out of combat
    SPELL_MIGHTY_MOJO               = 115964,   // Cosmetic aura while out of combat
    SPELL_VOODOO_DOLL_VISUAL        = 122151,
    SPELL_VOODOO_DOLL_SHARE         = 116000,   // SPELL_AURA_SHARE_DAMAGE_PCT: damage taken by the aura owner is copied to the aura caster
    SPELL_RIGHT_CROSS               = 117215,
    SPELL_LEFT_HOOK                 = 117218,
    SPELL_HAMMER_FIST               = 117219,
    SPELL_SWEEPING_KICK             = 117222,
    SPELL_FRENZY                    = 117752,
    SPELL_RELEASE_SPIRIT            = 118580,   // Summons Gara'jal's ghost (61140)
    SPELL_FINAL_DESTINATION         = 118469,   // Berserk at 6 minutes
    SPELL_GARAJAL_BONUS             = 132190,

    // Shadowy Minion / Severer of Souls
    SPELL_SHADOWY_MINION_COSMETIC   = 118086,
    SPELL_SOUL_SEVERER_COSMETIC     = 120677,
    SPELL_SHADOW_BOLT               = 122118,
    SPELL_SPIRITUAL_GRASP           = 118421,

    // Spirit Totem / Spirit World
    SPELL_CONDUIT_TO_SPIRIT_REALM   = 116827,
    SPELL_CROSSED_OVER              = 116161,   // Normal and heroic: heal the spirit to 90% within 30s or die
    SPELL_CROSSED_OVER_LFR          = 116260,   // Raid Finder: returns to the body when it expires
    SPELL_CLONE                     = 119051,
    SPELL_CLONE_VISUAL              = 119053,
    SPELL_LIFE_FRAGILE_THREAD       = 116227,
    SPELL_REVITALIZED_SPIRIT        = 120717,   // Overrides an action button with Return Soul (120715)
    SPELL_FRAIL_SOUL                = 117723,   // Heroic: cannot cross over again for a while

    // Gara'jal's ghost
    SPELL_SPIRIT_HOVER              = 75333,
    SPELL_GHOST_VISUAL              = 91218,
    SPELL_SPIRITUAL_PORTAL          = 118581,   // Summons the Gate to the Spirit World (61172)
    SPELL_VISUAL_PORTAL             = 118661,

    // Intro totems
    SPELL_CHANNEL_SPIRIT_TOTEM      = 116833
};

enum GarajalEvents
{
    EVENT_SECONDARY_ATTACK          = 1,
    EVENT_SUMMON_TOTEM,
    EVENT_SUMMON_SHADOWY_MINION,
    EVENT_VOODOO_DOLL,
    EVENT_BANISHMENT,
    EVENT_FINAL_DESTINATION,

    // Shadowy Minion
    EVENT_SHADOW_BOLT,
    EVENT_SPIRITUAL_GRASP,

    // Gara'jal's ghost
    EVENT_GROWTH,
    EVENT_TALK_DEATH,
    EVENT_SUMMON_PORTAL,
    EVENT_DISAPPEAR
};

enum GarajalTexts
{
    // Gara'jal the Spiritbinder (60143)
    TALK_AGGRO                      = 0,
    TALK_SLAY                       = 1,
    TALK_FRENZY                     = 2,
    TALK_BANISHMENT                 = 3,
    TALK_VOODOO_DOLLS_EMOTE         = 4,
    TALK_VOODOO_DOLL_WHISPER        = 5,
    TALK_SPIRIT_TOTEM_EMOTE         = 6,
    TALK_SPIRIT_TOTEM_EMOTE_LFR     = 7,
    TALK_FRENZY_EMOTE               = 8,
    TALK_BANISHED_WHISPER           = 9,
    TALK_CROSSED_OVER_WHISPER       = 10,
    TALK_REVITALIZED_WHISPER        = 11,

    // Gara'jal's ghost (61140): four consecutive groups
    TALK_GHOST_DEATH_FIRST          = 0,
    TALK_GHOST_DEATH_LAST           = 3
};

enum GarajalMisc
{
    NPC_GATE_TO_THE_SPIRIT_WORLD    = 61172,
    NPC_PLAYER_MIRROR_IMAGE         = 60266,    // The body left behind by Cross Over (116195)

    PHASE_SPIRIT_WORLD              = 173,      // Phase of the Banishment / Crossed Over auras (SPELL_AURA_PHASE MiscValueB)
    DISPLAY_INVISIBLE               = 11686,

    MAX_CROSS_OVER_PER_TOTEM        = 3
};

Position const GarajalRoomCenter = { 4277.08f, 1341.35f, 454.55f, 0.0f };
float const GarajalRoomSpawnRadius = 30.0f;

namespace
{
bool HasCrossedOver(Unit const* unit)
{
    return unit->HasAura(SPELL_CROSSED_OVER) || unit->HasAura(SPELL_CROSSED_OVER_LFR);
}

// Grid searchers are phase-aware: a spirit world creature only finds spirit world players and vice versa
Player* SelectRandomVisiblePlayer(Creature* searcher, float range)
{
    std::vector<Player*> players;
    searcher->GetPlayerListInGrid(players, range);
    players.erase(std::remove_if(players.begin(), players.end(), [](Player const* player) { return player->IsGameMaster(); }), players.end());
    if (players.empty())
        return nullptr;

    return Trinity::Containers::SelectRandomContainerElement(players);
}

void GarajalWhisper(InstanceScript* instance, uint8 textId, Player* target)
{
    if (!instance)
        return;

    if (Creature* garajal = instance->GetCreature(DATA_GARAJAL))
        if (garajal->IsAIEnabled())
            garajal->AI()->Talk(textId, target);
}
}

// 60143 - Gara'jal the Spiritbinder
struct boss_garajal : public BossAI
{
    boss_garajal(Creature* creature) : BossAI(creature, DATA_GARAJAL), _frenzied(false) { }

    void Reset() override
    {
        _Reset();
        _frenzied = false;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        RemoveEncounterAuras();

        me->AddAura(SPELL_MIGHTY_MOJO, me);
        DoCastSelf(SPELL_TAP_THE_SPIRIT_WORLD, true);
        me->SetReactState(REACT_PASSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        // Can't be pulled from outside of his room
        if (who->GetPositionX() < 4240.0f || who->GetPositionY() > 1380.0f)
        {
            EnterEvadeMode(EvadeReason::Other);
            return;
        }

        _JustEngagedWith(who);
        if (instance->GetBossState(DATA_GARAJAL) != IN_PROGRESS)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_MIGHTY_MOJO);
        me->RemoveAurasDueToSpell(SPELL_TAP_THE_SPIRIT_WORLD);
        me->InterruptNonMeleeSpells(false);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(TALK_AGGRO);

        events.ScheduleEvent(EVENT_SECONDARY_ATTACK, 5s, 10s);
        events.ScheduleEvent(EVENT_SUMMON_TOTEM, 27500ms, 32500ms);
        events.ScheduleEvent(EVENT_SUMMON_SHADOWY_MINION, 10s, 15s);
        events.ScheduleEvent(EVENT_BANISHMENT, 90s);
        events.ScheduleEvent(EVENT_VOODOO_DOLL, 2500ms);
        events.ScheduleEvent(EVENT_FINAL_DESTINATION, 361s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        RemoveEncounterAuras();

        DoCastSelf(SPELL_RELEASE_SPIRIT, true);

        if (Creature* lorewalkerCho = GetClosestCreatureWithEntry(me, NPC_LOREWALKER_CHO, 200.0f))
        {
            if (lorewalkerCho->IsAIEnabled())
            {
                lorewalkerCho->AI()->DoAction(ACTION_CONTINUE_ESCORT);
                lorewalkerCho->AI()->DoAction(ACTION_RUN);
            }
        }

        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            me->CastSpell(player, SPELL_GARAJAL_BONUS, true);
        });
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(TALK_SLAY);
    }

    // The Shadowy Minions, Severers of Souls and Spirit Totems are not zoned in: several of them live in the spirit world
    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_frenzied || !me->HealthBelowPctDamaged(20, damage))
            return;

        _frenzied = true;
        DoCastSelf(SPELL_FRENZY, true);
        Talk(TALK_FRENZY);
        Talk(TALK_FRENZY_EMOTE);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SECONDARY_ATTACK:
            {
                uint32 spellId = RAND(SPELL_RIGHT_CROSS, SPELL_LEFT_HOOK, SPELL_HAMMER_FIST, SPELL_SWEEPING_KICK);
                DoCastVictim(spellId, true);
                events.ScheduleEvent(EVENT_SECONDARY_ATTACK, 5s, 10s);
                break;
            }
            case EVENT_SUMMON_TOTEM:
                Talk(IsLFR() ? TALK_SPIRIT_TOTEM_EMOTE_LFR : TALK_SPIRIT_TOTEM_EMOTE);
                me->SummonCreature(NPC_SPIRIT_TOTEM, me->GetRandomPoint(GarajalRoomCenter, GarajalRoomSpawnRadius), TEMPSUMMON_CORPSE_DESPAWN);
                events.ScheduleEvent(EVENT_SUMMON_TOTEM, 47500ms, 52500ms);
                break;
            case EVENT_SUMMON_SHADOWY_MINION:
                me->SummonCreature(NPC_SHADOWY_MINION_REAL, me->GetRandomPoint(GarajalRoomCenter, GarajalRoomSpawnRadius), TEMPSUMMON_CORPSE_DESPAWN);
                events.ScheduleEvent(EVENT_SUMMON_SHADOWY_MINION, 10s, 15s);
                break;
            case EVENT_VOODOO_DOLL:
                SelectVoodooDolls();
                break;
            case EVENT_BANISHMENT:
                BanishTank();
                events.ScheduleEvent(EVENT_VOODOO_DOLL, 5s);
                events.ScheduleEvent(EVENT_BANISHMENT, 90s);
                break;
            case EVENT_FINAL_DESTINATION:
                DoCastSelf(SPELL_FINAL_DESTINATION, true);
                break;
            default:
                break;
        }
    }

private:
    void RemoveEncounterAuras()
    {
        for (uint32 spellId : { SPELL_VOODOO_DOLL_VISUAL, SPELL_VOODOO_DOLL_SHARE, SPELL_CLONE_VISUAL, SPELL_CROSSED_OVER, SPELL_CROSSED_OVER_LFR,
            SPELL_LIFE_FRAGILE_THREAD, SPELL_REVITALIZED_SPIRIT, SPELL_FRAIL_SOUL, SPELL_SOUL_SEVER_DAMAGE, SPELL_SOUL_SEVER_SUICIDE, SPELL_BANISHMENT })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void RemoveVoodooDolls()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_VOODOO_DOLL_VISUAL);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_VOODOO_DOLL_SHARE);
    }

    // The current tank and 2 (3 in 25-man) random players become Voodoo Dolls: damage the tank takes is copied to the others.
    void SelectVoodooDolls()
    {
        RemoveVoodooDolls();

        Unit* tank = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true);
        if (!tank)
            return;

        Talk(TALK_VOODOO_DOLLS_EMOTE);
        me->AddAura(SPELL_VOODOO_DOLL_VISUAL, tank);
        Talk(TALK_VOODOO_DOLL_WHISPER, tank);

        uint8 const extraDolls = Is25ManRaid() ? 3 : 2;
        for (uint8 i = 0; i < extraDolls; ++i)
        {
            Unit* doll = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false, -int32(SPELL_VOODOO_DOLL_VISUAL));
            if (!doll)
                break;

            me->AddAura(SPELL_VOODOO_DOLL_VISUAL, doll);
            Talk(TALK_VOODOO_DOLL_WHISPER, doll);

            // The doll is the caster of the share aura on the tank, so it receives a copy of the tank's damage
            doll->AddAura(SPELL_VOODOO_DOLL_SHARE, tank);
        }
    }

    // The tank is sent to the spirit world with 1 (3 in heroic) Severer of Souls, which must die within 30 seconds
    void BanishTank()
    {
        RemoveVoodooDolls();

        Unit* tank = me->GetVictim();
        if (!tank || tank->GetTypeId() != TYPEID_PLAYER)
            return;

        Talk(TALK_BANISHMENT);
        Talk(TALK_BANISHED_WHISPER, tank);

        me->AddAura(SPELL_BANISHMENT, tank);
        me->AddAura(SPELL_SOUL_SEVER_SUICIDE, tank);
        me->AddAura(SPELL_SOUL_SEVER_DAMAGE, tank);

        uint8 const severerCount = IsHeroic() ? 3 : 1;
        for (uint8 i = 0; i < severerCount; ++i)
        {
            Position pos = tank->GetPosition();
            pos.RelocateOffset({ 2.0f, 2.0f, 0.0f });
            if (TempSummon* severer = me->SummonCreature(NPC_SOUL_CUTTER, pos, TEMPSUMMON_TIMED_DESPAWN, 30s))
                severer->GetThreatManager().AddThreat(tank, 10000.0f);
        }

        ResetThreatList();
    }

    bool _frenzied;
};

// 61140 - Gara'jal the Spiritbinder (ghost released at his death)
struct npc_garajal_ghost : public ScriptedAI
{
    npc_garajal_ghost(Creature* creature) : ScriptedAI(creature), _ghostScale(1.0f), _nextText(TALK_GHOST_DEATH_FIRST) { }

    void Reset() override
    {
        _events.Reset();
        _nextText = TALK_GHOST_DEATH_FIRST;

        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->AddAura(SPELL_GHOST_VISUAL, me);
        me->AddAura(SPELL_MIGHTY_MOJO, me);
        me->AddAura(SPELL_SPIRIT_HOVER, me);

        _ghostScale = me->GetObjectScale();
        me->SetObjectScale(_ghostScale / 10.0f);

        _events.ScheduleEvent(EVENT_GROWTH, 200ms);
        _events.ScheduleEvent(EVENT_TALK_DEATH, 4s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_GATE_TO_THE_SPIRIT_WORLD)
            return;

        _portalGuid = summon->GetGUID();
        summon->SetReactState(REACT_PASSIVE);
        summon->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        summon->SetUninteractible(true);
        summon->CastSpell(summon, SPELL_VISUAL_PORTAL, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GROWTH:
                    if (me->GetObjectScale() < _ghostScale)
                    {
                        me->SetObjectScale(std::min(_ghostScale, me->GetObjectScale() + _ghostScale / 10.0f));
                        _events.ScheduleEvent(EVENT_GROWTH, 200ms);
                    }
                    break;
                case EVENT_TALK_DEATH:
                    Talk(_nextText);
                    if (_nextText < TALK_GHOST_DEATH_LAST)
                    {
                        ++_nextText;
                        _events.ScheduleEvent(EVENT_TALK_DEATH, 7s);
                    }
                    else
                        _events.ScheduleEvent(EVENT_SUMMON_PORTAL, 6s);
                    break;
                case EVENT_SUMMON_PORTAL:
                    DoCastSelf(SPELL_SPIRITUAL_PORTAL, true);
                    _events.ScheduleEvent(EVENT_DISAPPEAR, 5s);
                    break;
                case EVENT_DISAPPEAR:
                    if (Creature* portal = ObjectAccessor::GetCreature(*me, _portalGuid))
                        portal->DespawnOrUnsummon(5s);
                    me->DespawnOrUnsummon(500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _portalGuid;
    float _ghostScale;
    uint8 _nextText;
};

// 60240 - Spirit Totem: up to three nearby players cross over to the spirit world when it is destroyed
struct npc_garajal_spirit_totem : public ScriptedAI
{
    npc_garajal_spirit_totem(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        me->AddAura(SPELL_CONDUIT_TO_SPIRIT_REALM, me);
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetReactState(REACT_PASSIVE);
    }

    void JustDied(Unit* /*killer*/) override
    {
        uint32 const crossOverSpell = me->GetMap()->IsLFR() ? SPELL_CROSSED_OVER_LFR : SPELL_CROSSED_OVER;

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, 6.0f);

        uint8 count = 0;
        for (Player* player : players)
        {
            if (player->IsGameMaster() || player->HasAura(SPELL_VOODOO_DOLL_VISUAL) || player->HasAura(SPELL_FRAIL_SOUL) || HasCrossedOver(player))
                continue;

            player->CastSpell(player, crossOverSpell, true);
            if (crossOverSpell == SPELL_CROSSED_OVER)
                GarajalWhisper(_instance, TALK_CROSSED_OVER_WHISPER, player);

            if (++count >= MAX_CROSS_OVER_PER_TOTEM)
                break;
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_instance && _instance->GetBossState(DATA_GARAJAL) != IN_PROGRESS)
            me->DespawnOrUnsummon();
    }

private:
    InstanceScript* _instance;
};

// 60940 - Shadowy Minion (real world, untargetable, casts Spiritual Grasp)
// 60184 - Shadowy Minion (spirit world, casts Shadow Bolt)
struct npc_garajal_shadowy_minion : public ScriptedAI
{
    npc_garajal_shadowy_minion(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (me->GetEntry() == NPC_SHADOWY_MINION_SPIRIT)
        {
            PhasingHandler::AddPhase(me, PHASE_SPIRIT_WORLD, true);
            return;
        }

        // The real world minion is an orb; its two spirit world halves carry the minion model
        me->SetDisplayId(DISPLAY_INVISIBLE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);

        for (uint8 i = 0; i < 2; ++i)
            if (TempSummon* spirit = me->SummonCreature(NPC_SHADOWY_MINION_SPIRIT, me->GetPosition(), TEMPSUMMON_CORPSE_DESPAWN))
                _spiritGuids.push_back(spirit->GetGUID());
    }

    void Reset() override
    {
        _events.Reset();
        me->AddAura(SPELL_SHADOWY_MINION_COSMETIC, me);

        if (me->GetEntry() == NPC_SHADOWY_MINION_REAL)
            _events.ScheduleEvent(EVENT_SPIRITUAL_GRASP, 2s, 5s);
        else
            _events.ScheduleEvent(EVENT_SHADOW_BOLT, 2s, 5s);
    }

    // Killing one of the spirit world halves removes the whole minion
    void SummonedCreatureDies(Creature* /*summon*/, Unit* /*killer*/) override
    {
        DespawnWithSpirits();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_instance && _instance->GetBossState(DATA_GARAJAL) != IN_PROGRESS)
        {
            DespawnWithSpirits();
            return;
        }

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHADOW_BOLT:
                    if (Player* target = SelectRandomVisiblePlayer(me, 100.0f))
                        DoCast(target, SPELL_SHADOW_BOLT);
                    _events.ScheduleEvent(EVENT_SHADOW_BOLT, 2s, 3s);
                    break;
                case EVENT_SPIRITUAL_GRASP:
                    if (Player* target = SelectRandomVisiblePlayer(me, 100.0f))
                        DoCast(target, SPELL_SPIRITUAL_GRASP);
                    _events.ScheduleEvent(EVENT_SPIRITUAL_GRASP, 5s, 8s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void DespawnWithSpirits()
    {
        for (ObjectGuid const& guid : _spiritGuids)
            if (Creature* spirit = ObjectAccessor::GetCreature(*me, guid))
                spirit->DespawnOrUnsummon();

        _spiritGuids.clear();
        me->DespawnOrUnsummon();
    }

    InstanceScript* _instance;
    EventMap _events;
    GuidVector _spiritGuids;
};

// 62003 - Severer of Souls (spirit world)
struct npc_garajal_severer_of_souls : public ScriptedAI
{
    npc_garajal_severer_of_souls(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        PhasingHandler::AddPhase(me, PHASE_SPIRIT_WORLD, true);
    }

    void Reset() override
    {
        me->AddAura(SPELL_SOUL_SEVERER_COSMETIC, me);
    }

    // The banished player returns only once every Severer of Souls is dead
    void JustDied(Unit* /*killer*/) override
    {
        std::list<Creature*> severers;
        me->GetCreatureListWithEntryInGrid(severers, NPC_SOUL_CUTTER, 200.0f);
        for (Creature* severer : severers)
            if (severer != me && severer->IsAlive())
                return;

        if (!_instance)
            return;

        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BANISHMENT);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOUL_SEVER_SUICIDE);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOUL_SEVER_DAMAGE);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_instance && _instance->GetBossState(DATA_GARAJAL) != IN_PROGRESS)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
};

// 60266 - Player Mirror Image: the body a player leaves behind in the real world while Crossed Over (summoned by 116195)
struct npc_garajal_player_mirror_image : public ScriptedAI
{
    npc_garajal_player_mirror_image(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _checkTimer(500) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        _playerGuid = player->GetGUID();

        // The body stays in the real world even when the summoner already is in the spirit world
        if (me->GetPhaseShift().HasPhase(PHASE_SPIRIT_WORLD))
            PhasingHandler::RemovePhase(me, PHASE_SPIRIT_WORLD, true);

        me->SetReactState(REACT_PASSIVE);
        player->AddAura(SPELL_CLONE, me);
        DoCastSelf(SPELL_LIFE_FRAGILE_THREAD, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 500;

        Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
        if (!player || !player->IsAlive() || !HasCrossedOver(player))
        {
            me->DespawnOrUnsummon();
            return;
        }

        // A spirit healed to 90% may return to its body with Return Soul
        if (player->HasAura(SPELL_CROSSED_OVER) && !player->HasAura(SPELL_REVITALIZED_SPIRIT) && player->GetHealthPct() >= 90.0f)
        {
            player->CastSpell(player, SPELL_REVITALIZED_SPIRIT, true);
            GarajalWhisper(_instance, TALK_REVITALIZED_WHISPER, player);
        }
    }

private:
    InstanceScript* _instance;
    ObjectGuid _playerGuid;
    uint32 _checkTimer;
};

// 60512, 60513 - Spirit Totem (intro decoration: the totems channel into the skull)
struct npc_garajal_spirit_totem_intro : public ScriptedAI
{
    npc_garajal_spirit_totem_intro(Creature* creature) : ScriptedAI(creature), _checkTimer(1000) { }

    void Reset() override
    {
        me->SetDisableGravity(true);
        if (me->GetEntry() == NPC_SPIRIT_TOTEM_SKULL_INTRO)
            me->SetDisplayId(DISPLAY_INVISIBLE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetEntry() != NPC_SPIRIT_TOTEM_INTRO)
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 1000;

        if (me->HasAura(SPELL_CHANNEL_SPIRIT_TOTEM))
            return;

        if (Creature* skull = me->FindNearestCreature(NPC_SPIRIT_TOTEM_SKULL_INTRO, 15.0f))
            DoCast(skull, SPELL_CHANNEL_SPIRIT_TOTEM, true);
    }

private:
    uint32 _checkTimer;
};

// 116161 - Crossed Over (effect 0: the spirit arrives in the spirit world at the effect's percentage of its health)
class spell_garajal_crossed_over : public SpellScript
{
    PrepareSpellScript(spell_garajal_crossed_over);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            target->SetHealth(target->CountPctFromMaxHealth(GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_garajal_crossed_over::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 116161, 116260 - Crossed Over (aura): ghost visual while in the spirit world, back to the body when it ends
class spell_garajal_crossed_over_aura : public AuraScript
{
    PrepareAuraScript(spell_garajal_crossed_over_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CLONE_VISUAL, SPELL_REVITALIZED_SPIRIT, SPELL_LIFE_FRAGILE_THREAD });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_CLONE_VISUAL, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_CLONE_VISUAL);
        target->RemoveAurasDueToSpell(SPELL_REVITALIZED_SPIRIT);
        target->RemoveAurasDueToSpell(SPELL_LIFE_FRAGILE_THREAD);

        // The phase is already removed here, so the searcher sees the body in the real world
        std::list<Creature*> bodies;
        target->GetCreatureListWithEntryInGrid(bodies, NPC_PLAYER_MIRROR_IMAGE, 200.0f);
        for (Creature* body : bodies)
        {
            TempSummon* summon = body->ToTempSummon();
            if (!summon || summon->GetSummonerGUID() != target->GetGUID())
                continue;

            if (target->IsAlive())
                target->NearTeleportTo(body->GetPosition());
            body->DespawnOrUnsummon();
            break;
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_garajal_crossed_over_aura::AfterApply, EFFECT_ALL, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_garajal_crossed_over_aura::AfterRemove, EFFECT_ALL, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 120715 - Return Soul
class spell_garajal_return_soul : public SpellScript
{
    PrepareSpellScript(spell_garajal_return_soul);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CROSSED_OVER, SPELL_CROSSED_OVER_LFR, SPELL_FRAIL_SOUL });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        // Life's Fragile Thread and Revitalized Spirit are removed by the spell's own effects
        target->SetHealth(target->CountPctFromCurHealth(30));
        if (target->GetMap()->IsHeroic())
            target->AddAura(SPELL_FRAIL_SOUL, target);
        target->RemoveAurasDueToSpell(SPELL_CROSSED_OVER);
        target->RemoveAurasDueToSpell(SPELL_CROSSED_OVER_LFR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_garajal_return_soul::HandleScript, EFFECT_0, SPELL_EFFECT_REMOVE_AURA);
    }
};

// 118469 - Final Destination
class spell_garajal_final_destination : public AuraScript
{
    PrepareAuraScript(spell_garajal_final_destination);

    // The periodic trigger spell (133382) is not in the 7.3.5 client data: kill every player directly
    void OnTick(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->GetMap()->DoOnPlayers([caster](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster())
                Unit::Kill(caster, player);
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_garajal_final_destination::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_boss_garajal()
{
    RegisterMogushanVaultCreatureAI(boss_garajal);
    RegisterMogushanVaultCreatureAI(npc_garajal_ghost);
    RegisterMogushanVaultCreatureAI(npc_garajal_spirit_totem);
    RegisterMogushanVaultCreatureAI(npc_garajal_shadowy_minion);
    RegisterMogushanVaultCreatureAI(npc_garajal_severer_of_souls);
    RegisterMogushanVaultCreatureAI(npc_garajal_player_mirror_image);
    RegisterMogushanVaultCreatureAI(npc_garajal_spirit_totem_intro);
    RegisterSpellScript(spell_garajal_crossed_over);
    RegisterSpellScript(spell_garajal_crossed_over_aura);
    RegisterSpellScript(spell_garajal_return_soul);
    RegisterSpellScript(spell_garajal_final_destination);
}
