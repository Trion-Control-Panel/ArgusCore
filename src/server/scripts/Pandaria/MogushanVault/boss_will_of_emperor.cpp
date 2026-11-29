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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum WoESpells
{
    // Jan-xi and Qin-xi
    SPELL_STOMP_JAN                 = 116969,
    SPELL_STOMP_QIN                 = 132425,
    SPELL_DEVASTATING_ARC           = 117006,   // cone dummy, triggers 116835
    SPELL_DEVASTATING_ARC_DAMAGE    = 116835,
    SPELL_MAGNETIZED_QIN            = 116818,
    SPELL_MAGNETIC_PULL_QIN         = 116819,
    SPELL_MAGNETIZED_JAN            = 117195,
    SPELL_MAGNETIC_PULL_JAN         = 117194,
    SPELL_FREEZE_ANIM               = 16245,
    SPELL_OPPORTUNISTIC_STRIKE      = 116808,   // player aura, overrides an action button with 116809
    SPELL_OPPORTUNISTIC_STRIKE_HIT  = 116809,
    SPELL_GROWING_OPPORTUNITY_JAN   = 117854,
    SPELL_GROWING_OPPORTUNITY_QIN   = 132422,

    // Ancient Mogu Machine
    SPELL_TITAN_GAS                 = 116779,
    SPELL_TITAN_GAS_DAMAGE          = 116782,
    SPELL_TITAN_GAS_AURA            = 116803,
    SPELL_TITAN_GAS_AURA_2          = 118327,
    SPELL_TITAN_GAS_HEROIC          = SPELL_WOE_TITAN_GAS,

    // Emperor's Rage
    SPELL_FOCUSED_ASSAULT           = 116525,
    SPELL_UNARMORED                 = 116535,

    // Emperor's Courage
    SPELL_FOCUSED_DEFENSE           = 116778,
    SPELL_IMPEDING_THRUST           = 117485,
    SPELL_HALF_PLATE                = 116537,
    SPELL_PHALANX_WALL              = 116549,

    // Emperor's Strength
    SPELL_ENERGIZING_SMASH          = 116550,
    SPELL_ENERGIZING_SMASH_VISUAL   = 116556,   // triggers Energized on the caster
    SPELL_ENERGIZED                 = 116605,
    SPELL_FULL_PLATE                = 116540,

    // Titan Spark (heroic)
    SPELL_SUMMON_TITAN_SPARK        = 117746,
    SPELL_FOCUSED_ENERGY            = 116829,
    SPELL_ENERGY_OF_CREATION        = 116805,
    SPELL_ENERGY_VISUAL             = 127758,

    // Spawn visuals
    SPELL_TERRACOTTA_SKYBEAM_S      = 118063,
    SPELL_TERRACOTTA_SKYBEAM_M      = 118060,
    SPELL_TERRACOTTA_SPAWN          = 118165,

    // General Purpose Bunny JMF
    SPELL_COSMETIC_LIGHTNING        = 127732,

    // "Show Me Your Moves!" (6455): criteria 19105 (kill Jan-xi) requires this aura on the player (modifier tree 3051)
    SPELL_ACHIEVEMENT_SHOW_ME_MOVES = 127762
};

enum WoEEvents
{
    // Jan-xi and Qin-xi
    EVENT_BOSS_SKYBEAM              = 1,
    EVENT_BOSS_SPAWN_IN,
    EVENT_BOSS_SHOW,
    EVENT_BOSS_JUMP,
    EVENT_BOSS_ENGAGE,
    EVENT_SUMMON_RAGE,
    EVENT_SUMMON_STRENGTH,
    EVENT_SUMMON_COURAGE,
    EVENT_DEVASTATING_COMBO,
    EVENT_COMBO_FREEZE,
    EVENT_CHECK_MAGNETIC_ARMOR,

    // Emperor's constructs
    EVENT_ADD_SKYBEAM,
    EVENT_ADD_SPAWN_IN,
    EVENT_ADD_SHOW,
    EVENT_ADD_JUMP,
    EVENT_RAGE_FIXATE,
    EVENT_PHALANX_WALL,
    EVENT_IMPEDING_THRUST,
    EVENT_FOCUSED_DEFENSE,
    EVENT_ENERGIZING_SMASH,

    // Titan Spark
    EVENT_SPARK_CHECK,

    // Ancient Mogu Machine
    EVENT_TITAN_GAS,
    EVENT_TITAN_GAS_END
};

enum WoEActions
{
    ACTION_WOE_ACTIVATE             = 100,
    ACTION_WOE_RESET                = 101,
    ACTION_WOE_MACHINE_ACTIVATE     = 102,
    ACTION_WOE_MACHINE_STOP         = 103
};

// All texts are said by the Ancient Mogu Machine
enum WoETexts
{
    TALK_MACHINE_ACTIVATE           = 0,
    TALK_MACHINE_RAGE               = 1,
    TALK_MACHINE_STRENGTH           = 2,
    TALK_MACHINE_COURAGE            = 3,
    TALK_MACHINE_GAS_START          = 4,
    TALK_MACHINE_GAS_END            = 5,
    TALK_MACHINE_BOSSES             = 6,
    EMOTE_MACHINE_ACTIVATE          = 7,
    EMOTE_BOSSES_APPEAR             = 8,
    EMOTE_STRENGTH_APPEARS          = 9,
    EMOTE_COURAGE_APPEARS           = 10,
    EMOTE_TITAN_GAS                 = 11,
    EMOTE_TITAN_GAS_HEROIC          = 12
};

enum WoEMisc
{
    DISPLAY_BOSS_INVISIBLE          = 15880,
    DISPLAY_ADD_INVISIBLE           = 11686,

    POINT_ADD_LANDED                = 1,
    POINT_BOSS_LANDED               = 2
};

Position const WoERoomCenter = { 3869.67f, 1550.34f, 362.282f, 0.0f };
float const WoEFloorZ = 362.19f;
float const WoEJumpDistance = 15.0f;
float const WoEComboRange = 12.0f;
float const WoEMagneticRange = 16.0f;

// Alcoves the Emperor's constructs appear in
Position const WoEAlcoves[] =
{
    { 3810.64f, 1550.48f, 428.737f, 6.27265f    },
    { 3811.0f,  1550.39f, 367.725f, 6.2521f     },
    { 3811.62f, 1536.66f, 398.334f, 0.749377f   },
    { 3811.95f, 1536.81f, 428.738f, 0.172334f   },
    { 3811.99f, 1536.68f, 367.726f, 0.22558f    },
    { 3812.12f, 1550.07f, 398.25f,  0.00872824f },
    { 3812.12f, 1564.02f, 428.738f, 5.77924f    },
    { 3812.33f, 1564.24f, 367.726f, 6.03922f    },
    { 3812.83f, 1563.62f, 367.643f, 5.77969f    },
    { 3813.13f, 1563.47f, 398.252f, 5.77872f    },
    { 3813.35f, 1537.36f, 367.643f, 0.150286f   },
    { 3831.79f, 1602.73f, 398.912f, 5.41683f    },
    { 3832.32f, 1498.53f, 368.308f, 0.842962f   },
    { 3850.7f,  1613.53f, 368.308f, 5.07364f    },
    { 3851.34f, 1486.52f, 368.308f, 1.23063f    },
    { 3873.93f, 1615.6f,  429.237f, 4.68575f    },
    { 3874.22f, 1484.84f, 429.236f, 1.57923f    },
    { 3874.31f, 1483.42f, 368.308f, 1.55837f    },
    { 3874.32f, 1618.01f, 368.308f, 4.71767f    },
    { 3874.55f, 1483.5f,  398.912f, 1.59109f    },
    { 3874.61f, 1617.9f,  398.912f, 4.75497f    },
    { 3894.75f, 1485.93f, 368.308f, 1.48814f    },
    { 3895.03f, 1483.62f, 398.912f, 1.48814f    },
    { 3895.25f, 1485.82f, 368.226f, 1.56936f    },
    { 3895.53f, 1617.47f, 398.912f, 4.8269f     },
    { 3895.62f, 1485.9f,  398.829f, 1.56936f    }
};

uint32 const WoEAlcoveCount = std::size(WoEAlcoves);

// Encounter auras removed from the players on a wipe or a kill
uint32 const WoEPlayerAuras[] =
{
    SPELL_DEVASTATING_ARC_DAMAGE, SPELL_STOMP_JAN, SPELL_STOMP_QIN, SPELL_MAGNETIZED_QIN, SPELL_MAGNETIZED_JAN, SPELL_OPPORTUNISTIC_STRIKE,
    SPELL_GROWING_OPPORTUNITY_JAN, SPELL_GROWING_OPPORTUNITY_QIN, SPELL_TITAN_GAS_DAMAGE, SPELL_TITAN_GAS_AURA, SPELL_TITAN_GAS_AURA_2,
    SPELL_FOCUSED_ASSAULT, SPELL_FOCUSED_DEFENSE, SPELL_IMPEDING_THRUST, SPELL_FOCUSED_ENERGY, SPELL_ENERGY_OF_CREATION, SPELL_ENERGIZING_SMASH
};

namespace
{
bool WoEIsWipe(Map* map)
{
    for (MapReference const& ref : map->GetPlayers())
        if (Player* player = ref.GetSource())
            if (!player->IsGameMaster() && player->IsAlive())
                return false;

    return true;
}

// Living raid members (a dead player cannot strike)
uint32 WoECountRaidMembers(Map* map)
{
    uint32 count = 0;
    for (MapReference const& ref : map->GetPlayers())
        if (Player* player = ref.GetSource())
            if (!player->IsGameMaster() && player->IsAlive())
                ++count;

    return count;
}

// Living players get the achievement aura; the criteria (killing Jan-xi) checks it at the kill
void WoEApplyAchievementAura(Map* map)
{
    for (MapReference const& ref : map->GetPlayers())
        if (Player* player = ref.GetSource())
            if (!player->IsGameMaster() && player->IsAlive() && !player->HasAura(SPELL_ACHIEVEMENT_SHOW_ME_MOVES))
                player->AddAura(SPELL_ACHIEVEMENT_SHOW_ME_MOVES, player);
}

void WoERemovePlayerAuras(InstanceScript* instance)
{
    for (uint32 spellId : WoEPlayerAuras)
        instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
}

Creature* WoEGetMachine(WorldObject* source)
{
    return GetClosestCreatureWithEntry(source, NPC_ANCIENT_MOGU_MACHINE, 300.0f);
}

void WoEMachineTalk(WorldObject* source, uint8 textId)
{
    if (Creature* machine = WoEGetMachine(source))
        if (machine->IsAIEnabled())
            machine->AI()->Talk(textId);
}

// Starts the encounter; called by the Ancient Control Console (or the machine's fallback, see below)
bool WoEStartEncounter(InstanceScript* instance, WorldObject* source, Player* player)
{
    if (!instance)
        return false;

    EncounterState const state = instance->GetBossState(DATA_WILL_OF_EMPEROR);
    if (state == IN_PROGRESS || state == DONE)
        return false;

    if (!instance->CheckRequiredBosses(DATA_WILL_OF_EMPEROR, player))
        return false;

    Map* map = source->GetMap();
    Creature* janxi = map->GetCreature(instance->GetGuidData(NPC_JAN_XI));
    Creature* qinxi = map->GetCreature(instance->GetGuidData(NPC_QIN_XI));
    if (!janxi || !qinxi || !janxi->IsAlive() || !qinxi->IsAlive() || !janxi->IsAIEnabled() || !qinxi->IsAIEnabled())
        return false;

    instance->SetData(DATA_SHOW_ME_YOUR_MOVES, 0);
    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ACHIEVEMENT_SHOW_ME_MOVES);

    janxi->AI()->DoAction(ACTION_WOE_ACTIVATE);
    qinxi->AI()->DoAction(ACTION_WOE_ACTIVATE);

    if (Creature* machine = WoEGetMachine(source))
        if (machine->IsAIEnabled())
            machine->AI()->DoAction(ACTION_WOE_MACHINE_ACTIVATE);

    if (Creature* cho = GetClosestCreatureWithEntry(source, NPC_LOREWALKER_CHO, 100.0f))
        if (cho->IsAIEnabled())
            cho->AI()->DoAction(ACTION_TALK_WILL_OF_EMPEROR);

    return true;
}

// Wipe cleanup shared by both bosses (idempotent)
void WoEResetEncounter(Creature* source, InstanceScript* instance)
{
    if (Creature* machine = WoEGetMachine(source))
        if (machine->IsAIEnabled())
            machine->AI()->DoAction(ACTION_WOE_MACHINE_STOP);

    if (!instance)
        return;

    if (GameObject* console = source->GetMap()->GetGameObject(instance->GetGuidData(GOB_ANCIENT_CONTROL_CONSOLE)))
        console->RemoveFlag(GO_FLAG_NOT_SELECTABLE);

    instance->SetData(DATA_SHOW_ME_YOUR_MOVES, 0);
    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ACHIEVEMENT_SHOW_ME_MOVES);
    WoERemovePlayerAuras(instance);
}

Position WoEGetLandingPosition(Unit const* unit)
{
    float const orientation = unit->GetOrientation();
    return { unit->GetPositionX() + WoEJumpDistance * std::cos(orientation), unit->GetPositionY() + WoEJumpDistance * std::sin(orientation), WoEFloorZ,
        orientation };
}
}

// 60399 - Qin-xi
// 60400 - Jan-xi
struct boss_jin_qin_xi : public BossAI
{
    boss_jin_qin_xi(Creature* creature) : BossAI(creature, DATA_WILL_OF_EMPEROR), _active(false), _evading(false), _summonCourageNext(false),
        _comboArc(false), _comboPhase(0), _maxComboPhase(10) { }

    bool IsJanXi() const { return me->GetEntry() == NPC_JAN_XI; }
    uint32 GetStompSpell() const { return IsJanXi() ? SPELL_STOMP_JAN : SPELL_STOMP_QIN; }
    uint32 GetGrowingOpportunitySpell() const { return IsJanXi() ? SPELL_GROWING_OPPORTUNITY_JAN : SPELL_GROWING_OPPORTUNITY_QIN; }
    uint32 GetMagnetizedSpell() const { return IsJanXi() ? SPELL_MAGNETIZED_JAN : SPELL_MAGNETIZED_QIN; }
    uint32 GetOtherMagnetizedSpell() const { return IsJanXi() ? SPELL_MAGNETIZED_QIN : SPELL_MAGNETIZED_JAN; }
    uint32 GetMagneticPullSpell() const { return IsJanXi() ? SPELL_MAGNETIC_PULL_JAN : SPELL_MAGNETIC_PULL_QIN; }

    Creature* GetOtherBoss() const
    {
        if (!instance)
            return nullptr;

        return me->GetMap()->GetCreature(instance->GetGuidData(IsJanXi() ? NPC_QIN_XI : NPC_JAN_XI));
    }

    void Reset() override
    {
        _Reset();
        _active = false;
        _evading = false;
        _summonCourageNext = false;
        _magnetizedGuid.Clear();
        _strikers.clear();
        EndComboState();
        Hide();
    }

    // Dormant state: invisible, friendly and out of reach in the alcove
    void Hide()
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisplayId(DISPLAY_BOSS_INVISIBLE);
        me->LoadEquipment(0, true);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetUninteractible(true);
        me->SetImmuneToAll(true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_WOE_ACTIVATE:
                if (_active || !instance || instance->GetBossState(DATA_WILL_OF_EMPEROR) == DONE)
                    return;

                _active = true;
                me->setActive(true);
                instance->SetBossState(DATA_WILL_OF_EMPEROR, IN_PROGRESS);
                _maxComboPhase = IsHeroic() ? 20 : 10;   // 5 or 10 attacks, each attack is a wind-up phase and a release phase

                events.ScheduleEvent(EVENT_BOSS_SKYBEAM, 90s);
                // Jan-xi alone summons the constructs, to avoid double summons
                if (IsJanXi())
                    events.ScheduleEvent(EVENT_SUMMON_RAGE, 11s);
                break;
            case ACTION_WOE_RESET:
                if (_active)
                    EnterEvadeMode(EvadeReason::Other);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        // The constructs run their own spawn-in sequence: no zone-in-combat here
        summons.Summon(summon);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != POINT_BOSS_LANDED)
            return;

        me->SetUninteractible(false);
        me->SetImmuneToAll(false);
        me->HandleEmoteCommand(EMOTE_ONESHOT_BOW);
        events.ScheduleEvent(EVENT_BOSS_ENGAGE, 2s);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // The encounter is already IN_PROGRESS since the console activation
        if (instance)
            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_CHECK_MAGNETIC_ARMOR, 10s);
        events.ScheduleEvent(EVENT_DEVASTATING_COMBO, 13s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_active)
        {
            BossAI::EnterEvadeMode(why);
            return;
        }

        if (_evading)
            return;

        _evading = true;
        _active = false;

        WoEResetEncounter(me, instance);
        if (instance)
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (Creature* other = GetOtherBoss())
            if (other->IsAlive() && other->IsAIEnabled())
                other->AI()->DoAction(ACTION_WOE_RESET);

        summons.DespawnAll();
        // Respawns hidden in the alcove; sets the encounter to FAIL
        _DespawnAtEvade(10s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_active || !damage)
            return;

        if (damage >= me->GetHealth())
        {
            // Make sure every living player still carries the achievement aura when Jan-xi is credited
            if (instance && instance->GetData(DATA_SHOW_ME_YOUR_MOVES))
                WoEApplyAchievementAura(me->GetMap());
            return;
        }

        // Both constructs share one health pool
        if (Creature* other = GetOtherBoss())
        {
            if (other->IsAlive())
            {
                uint64 const newHealth = me->GetHealth() - damage;
                if (other->GetHealth() > newHealth)
                    other->SetHealth(newHealth);
            }
        }
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_OPPORTUNISTIC_STRIKE_HIT || !caster->IsPlayer() || !instance)
            return;

        if (instance->GetData(DATA_SHOW_ME_YOUR_MOVES))
            return;

        // Every raid member must strike this same construct within one unbalanced phase (the window between two combos)
        _strikers.insert(caster->GetGUID());
        if (_strikers.size() >= WoECountRaidMembers(me->GetMap()))
        {
            instance->SetData(DATA_SHOW_ME_YOUR_MOVES, 1);
            WoEApplyAchievementAura(me->GetMap());
        }
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        switch (spellInfo->Id)
        {
            case SPELL_DEVASTATING_ARC:
            case SPELL_DEVASTATING_ARC_DAMAGE:
            case SPELL_STOMP_JAN:
            case SPELL_STOMP_QIN:
                break;
            default:
                return;
        }

        Player* player = target->ToPlayer();
        if (!player)
            return;

        // Hit by the combo: no Opportunistic Strike for this player
        _comboPlayers.erase(player->GetGUID());
        player->RemoveAurasDueToSpell(GetGrowingOpportunitySpell());
    }

    void JustDied(Unit* killer) override
    {
        _active = false;

        // The two constructs die together; Jan-xi's kill credit must happen before the achievement aura is removed below
        if (Creature* other = GetOtherBoss())
            if (other->IsAlive())
                Unit::Kill(killer ? killer : me, other);

        _JustDied();

        if (!instance)
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (IsJanXi())
        {
            if (Creature* cho = GetClosestCreatureWithEntry(me, NPC_LOREWALKER_CHO, 60.0f))
                if (cho->IsAIEnabled())
                    cho->AI()->DoAction(ACTION_EMPERORS_DEATH);
        }
        else if (Creature* machine = WoEGetMachine(me))
        {
            if (machine->IsAIEnabled())
                machine->AI()->DoAction(ACTION_WOE_MACHINE_STOP);
            machine->KillSelf();
        }

        WoERemovePlayerAuras(instance);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ACHIEVEMENT_SHOW_ME_MOVES);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_active)
            return;

        if (WoEIsWipe(me->GetMap()))
        {
            EnterEvadeMode(EvadeReason::NoHostiles);
            return;
        }

        if (me->IsEngaged() && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BOSS_SKYBEAM:
                DoCastSelf(SPELL_TERRACOTTA_SKYBEAM_S, true);
                events.ScheduleEvent(EVENT_BOSS_SPAWN_IN, 6s);
                break;
            case EVENT_BOSS_SPAWN_IN:
                DoCastSelf(SPELL_TERRACOTTA_SPAWN, true);
                if (IsJanXi())
                    WoEMachineTalk(me, EMOTE_BOSSES_APPEAR);
                events.ScheduleEvent(EVENT_BOSS_SHOW, 500ms);
                break;
            case EVENT_BOSS_SHOW:
                me->RestoreDisplayId();
                me->LoadEquipment(1, true);
                // Only Qin-xi makes the machine talk, to avoid double voices
                if (!IsJanXi())
                    WoEMachineTalk(me, TALK_MACHINE_BOSSES);
                events.ScheduleEvent(EVENT_BOSS_JUMP, 2s);
                break;
            case EVENT_BOSS_JUMP:
                me->RestoreFaction();
                me->GetMotionMaster()->MoveJump(WoEGetLandingPosition(me), 20.0f, 10.0f, POINT_BOSS_LANDED);
                break;
            case EVENT_BOSS_ENGAGE:
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                break;
            case EVENT_SUMMON_RAGE:
            {
                // Two Emperor's Rage in two different alcoves, then a Strength or a Courage, alternating
                uint32 const first = urand(0, WoEAlcoveCount - 1);
                uint32 second = urand(0, WoEAlcoveCount - 2);
                if (second >= first)
                    ++second;

                me->SummonCreature(NPC_EMPEROR_RAGE, WoEAlcoves[first]);
                me->SummonCreature(NPC_EMPEROR_RAGE, WoEAlcoves[second]);

                events.ScheduleEvent(_summonCourageNext ? EVENT_SUMMON_COURAGE : EVENT_SUMMON_STRENGTH, 5s, 10s);
                _summonCourageNext = !_summonCourageNext;
                events.Repeat(32s, 40s);
                break;
            }
            case EVENT_SUMMON_STRENGTH:
                me->SummonCreature(NPC_EMPEROR_STRENGHT, WoEAlcoves[urand(0, WoEAlcoveCount - 1)]);
                break;
            case EVENT_SUMMON_COURAGE:
                me->SummonCreature(NPC_EMPEROR_COURAGE, WoEAlcoves[urand(0, WoEAlcoveCount - 1)]);
                break;
            case EVENT_DEVASTATING_COMBO:
                HandleDevastatingCombo();
                break;
            case EVENT_COMBO_FREEZE:
                DoCastSelf(SPELL_FREEZE_ANIM, true);
                ++_comboPhase;
                events.ScheduleEvent(EVENT_DEVASTATING_COMBO, 2300ms);
                break;
            case EVENT_CHECK_MAGNETIC_ARMOR:
                UpdateMagnetizedTarget();
                events.Repeat(500ms);
                break;
            default:
                break;
        }
    }

private:
    void StartCombo()
    {
        // A new combo ends the previous unbalanced phase
        _strikers.clear();
        _comboPlayers.clear();

        std::list<Player*> players;
        GetPlayerListInGrid(players, me, WoEComboRange);
        for (Player* player : players)
            if (!player->IsGameMaster())
                _comboPlayers.insert(player->GetGUID());

        me->SetCanMelee(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetCannotTurn(true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
    }

    void EndComboState()
    {
        _comboPhase = 0;
        _comboArc = false;
        _comboPlayers.clear();
        me->RemoveAurasDueToSpell(SPELL_FREEZE_ANIM);
        me->SetCanMelee(true);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetCannotTurn(false);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, false);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, false);
    }

    void HandleDevastatingCombo()
    {
        if (!_comboPhase)
            StartCombo();

        // Even phase: wind up the next attack in a new random direction
        if (!(_comboPhase % 2))
        {
            _comboArc = urand(0, 1) == 1;
            me->SetFacingTo(Position::NormalizeOrientation(me->GetOrientation() + frand(-0.75f, 0.75f)));

            if (_comboArc)
                events.ScheduleEvent(EVENT_COMBO_FREEZE, 300ms);
            else
            {
                me->HandleEmoteCommand(EMOTE_ONESHOT_STOMP);
                DoCastSelf(SPELL_FREEZE_ANIM, true);
                ++_comboPhase;
                events.ScheduleEvent(EVENT_DEVASTATING_COMBO, 2600ms);
            }
            return;
        }

        // Odd phase: release the attack
        me->RemoveAurasDueToSpell(SPELL_FREEZE_ANIM);
        DoCastSelf(_comboArc ? uint32(SPELL_DEVASTATING_ARC) : GetStompSpell(), true);
        ++_comboPhase;

        if (_comboPhase < _maxComboPhase)
        {
            // Players not hit so far build up towards an Opportunistic Strike
            for (ObjectGuid const& guid : _comboPlayers)
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    if (player->IsAlive())
                        me->AddAura(GetGrowingOpportunitySpell(), player);

            events.ScheduleEvent(EVENT_DEVASTATING_COMBO, 700ms);
            return;
        }

        // Combo done: players who dodged every attack can strike the unbalanced construct
        for (ObjectGuid const& guid : _comboPlayers)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
            {
                if (!player->IsAlive())
                    continue;

                player->RemoveAurasDueToSpell(GetGrowingOpportunitySpell());
                player->AddAura(SPELL_OPPORTUNISTIC_STRIKE, player);
            }
        }

        EndComboState();
        events.ScheduleEvent(EVENT_DEVASTATING_COMBO, 20s, 30s);
    }

    // Magnetic Armor: the current target is Magnetized and pulled back when it moves too far away
    void UpdateMagnetizedTarget()
    {
        Unit* victim = me->GetVictim();
        Player* victimPlayer = victim ? victim->ToPlayer() : nullptr;
        Player* magnetized = ObjectAccessor::GetPlayer(*me, _magnetizedGuid);

        if (magnetized && (!magnetized->IsAlive() || magnetized != victimPlayer))
        {
            magnetized->RemoveAurasDueToSpell(GetMagnetizedSpell(), me->GetGUID());
            magnetized = nullptr;
        }

        if (!magnetized && victimPlayer && victimPlayer->IsAlive() && !victimPlayer->HasAura(GetOtherMagnetizedSpell()))
            magnetized = victimPlayer;

        if (!magnetized)
        {
            _magnetizedGuid.Clear();
            return;
        }

        _magnetizedGuid = magnetized->GetGUID();
        if (!magnetized->HasAura(GetMagnetizedSpell(), me->GetGUID()))
            me->AddAura(GetMagnetizedSpell(), magnetized);

        if (me->GetDistance2d(magnetized) > WoEMagneticRange)
            DoCast(magnetized, GetMagneticPullSpell(), true);
    }

    bool _active;
    bool _evading;
    bool _summonCourageNext;
    bool _comboArc;
    uint8 _comboPhase;
    uint8 _maxComboPhase;
    ObjectGuid _magnetizedGuid;
    GuidSet _comboPlayers;
    GuidSet _strikers;
};

// 60396 - Emperor's Rage
// 60397 - Emperor's Strength
// 60398 - Emperor's Courage
struct mob_woe_add_generic : public ScriptedAI
{
    mob_woe_add_generic(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _started(false), _landed(false)
    {
        Hide();
    }

    void Hide()
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisplayId(DISPLAY_ADD_INVISIBLE);
        me->LoadEquipment(0, true);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetUninteractible(true);
        me->SetImmuneToAll(true);
    }

    void JustAppeared() override
    {
        if (_started)
            return;

        _started = true;
        Hide();

        if (me->GetEntry() == NPC_EMPEROR_RAGE || me->GetEntry() == NPC_EMPEROR_COURAGE)
        {
            me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
        }

        _events.ScheduleEvent(EVENT_ADD_SKYBEAM, 1s);
    }

    void Reset() override { }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // Constructs never walk back to their alcove
        me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != POINT_ADD_LANDED)
            return;

        _landed = true;
        me->SetUninteractible(false);
        me->SetImmuneToAll(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();

        switch (me->GetEntry())
        {
            case NPC_EMPEROR_RAGE:
                DoCastSelf(SPELL_UNARMORED, true);
                me->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
                _events.ScheduleEvent(EVENT_RAGE_FIXATE, 2s);
                break;
            case NPC_EMPEROR_COURAGE:
                me->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE);
                DoCastSelf(SPELL_HALF_PLATE, true);
                _events.ScheduleEvent(EVENT_PHALANX_WALL, 3s);
                _events.ScheduleEvent(EVENT_FOCUSED_DEFENSE, 3500ms);
                _events.ScheduleEvent(EVENT_IMPEDING_THRUST, 5s);
                break;
            case NPC_EMPEROR_STRENGHT:
                DoCastSelf(SPELL_FULL_PLATE, true);
                _events.ScheduleEvent(EVENT_ENERGIZING_SMASH, 5s, 10s);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (IsHeroic())
            DoCastSelf(SPELL_SUMMON_TITAN_SPARK, true);

        ClearFixateTarget();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_landed && !UpdateVictim())
            return;

        _events.Update(diff);

        // Emperor's Rage keeps hunting a new random player when its fixated target dies
        if (_landed && me->GetEntry() == NPC_EMPEROR_RAGE && !_fixateGuid.IsEmpty() && !GetLivingFixateTarget())
            FixateRandomPlayer(SPELL_FOCUSED_ASSAULT);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ADD_SKYBEAM:
                    DoCastSelf(me->GetEntry() == NPC_EMPEROR_RAGE ? SPELL_TERRACOTTA_SKYBEAM_S : SPELL_TERRACOTTA_SKYBEAM_M, true);
                    _events.ScheduleEvent(EVENT_ADD_SPAWN_IN, 6s);
                    break;
                case EVENT_ADD_SPAWN_IN:
                    DoCastSelf(SPELL_TERRACOTTA_SPAWN, true);
                    if (me->GetEntry() == NPC_EMPEROR_STRENGHT)
                        WoEMachineTalk(me, EMOTE_STRENGTH_APPEARS);
                    else if (me->GetEntry() == NPC_EMPEROR_COURAGE)
                        WoEMachineTalk(me, EMOTE_COURAGE_APPEARS);
                    _events.ScheduleEvent(EVENT_ADD_SHOW, 500ms);
                    break;
                case EVENT_ADD_SHOW:
                    me->RestoreDisplayId();
                    me->LoadEquipment(1, true);
                    switch (me->GetEntry())
                    {
                        case NPC_EMPEROR_RAGE:
                            WoEMachineTalk(me, TALK_MACHINE_RAGE);
                            break;
                        case NPC_EMPEROR_STRENGHT:
                            WoEMachineTalk(me, TALK_MACHINE_STRENGTH);
                            break;
                        default:
                            WoEMachineTalk(me, TALK_MACHINE_COURAGE);
                            break;
                    }
                    _events.ScheduleEvent(EVENT_ADD_JUMP, 2s);
                    break;
                case EVENT_ADD_JUMP:
                    me->RestoreFaction();
                    me->GetMotionMaster()->MoveJump(WoEGetLandingPosition(me), 20.0f, 10.0f, POINT_ADD_LANDED);
                    break;
                case EVENT_RAGE_FIXATE:
                    FixateRandomPlayer(SPELL_FOCUSED_ASSAULT);
                    break;
                case EVENT_PHALANX_WALL:
                    DoCastSelf(SPELL_PHALANX_WALL);
                    break;
                case EVENT_IMPEDING_THRUST:
                    if (me->GetVictim() && me->IsWithinMeleeRange(me->GetVictim()))
                    {
                        DoCastVictim(SPELL_IMPEDING_THRUST);
                        _events.Repeat(10s);
                    }
                    else
                        _events.Repeat(2s);
                    break;
                case EVENT_FOCUSED_DEFENSE:
                    if (!GetLivingFixateTarget())
                        FixateCourageTarget();
                    _events.Repeat(2s);
                    break;
                case EVENT_ENERGIZING_SMASH:
                    if (Unit* victim = me->GetVictim())
                    {
                        DoCastSelf(SPELL_ENERGIZING_SMASH);
                        // Each smash makes the construct Energized, widening the next ones
                        me->CastSpell(victim, SPELL_ENERGIZING_SMASH_VISUAL, true);
                    }
                    _events.Repeat(15s, 20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    Unit* GetLivingFixateTarget() const
    {
        Unit* target = ObjectAccessor::GetUnit(*me, _fixateGuid);
        return target && target->IsAlive() ? target : nullptr;
    }

    uint32 GetFixateSpell() const
    {
        return me->GetEntry() == NPC_EMPEROR_COURAGE ? SPELL_FOCUSED_DEFENSE : SPELL_FOCUSED_ASSAULT;
    }

    void ClearFixateTarget()
    {
        if (Unit* target = ObjectAccessor::GetUnit(*me, _fixateGuid))
            target->RemoveAurasDueToSpell(GetFixateSpell(), me->GetGUID());
        _fixateGuid.Clear();
        me->GetThreatManager().ClearFixate();
    }

    void Fixate(Unit* target, uint32 spellId)
    {
        ClearFixateTarget();

        me->GetThreatManager().AddThreat(target, 1.0f);
        me->GetThreatManager().FixateTarget(target);
        AttackStart(target);
        me->AddAura(spellId, target);
        _fixateGuid = target->GetGUID();
    }

    void FixateRandomPlayer(uint32 spellId)
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            Fixate(target, spellId);
        else
            ClearFixateTarget();
    }

    // Emperor's Courage goes for the tank farther away from it, or a random player when the constructs have no tank
    void FixateCourageTarget()
    {
        Unit* target = nullptr;
        if (_instance)
        {
            for (uint32 entry : { NPC_JAN_XI, NPC_QIN_XI })
            {
                Creature* boss = me->GetMap()->GetCreature(_instance->GetGuidData(entry));
                Unit* tank = boss && boss->IsAlive() ? boss->GetVictim() : nullptr;
                if (!tank || !tank->IsPlayer() || !tank->IsAlive())
                    continue;

                if (!target || me->GetDistance(tank) > me->GetDistance(target))
                    target = tank;
            }
        }

        if (target)
        {
            Fixate(target, SPELL_FOCUSED_DEFENSE);
            DoCast(target, SPELL_FOCUSED_DEFENSE, true);
        }
        else
            FixateRandomPlayer(SPELL_FOCUSED_DEFENSE);
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _fixateGuid;
    bool _started;
    bool _landed;
};

// 60480 - Titan Spark
struct mob_woe_titan_spark : public ScriptedAI
{
    mob_woe_titan_spark(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _exploded(false) { }

    void Reset() override { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->AddAura(SPELL_ENERGY_VISUAL, me);

        std::list<Player*> players;
        GetPlayerListInGrid(players, me, 300.0f);
        players.remove_if([](Player const* player) { return player->IsGameMaster(); });

        if (players.empty())
        {
            Explode();
            return;
        }

        Player* target = Trinity::Containers::SelectRandomContainerElement(players);
        _targetGuid = target->GetGUID();
        me->AddAura(SPELL_FOCUSED_ENERGY, target);
        me->GetMotionMaster()->MoveChase(target);
        _events.ScheduleEvent(EVENT_SPARK_CHECK, 200ms);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void JustDied(Unit* /*killer*/) override
    {
        RemoveFocusedEnergy();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_exploded)
            return;

        if (!_instance || _instance->GetBossState(DATA_WILL_OF_EMPEROR) != IN_PROGRESS)
        {
            RemoveFocusedEnergy();
            me->DespawnOrUnsummon();
            return;
        }

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SPARK_CHECK)
        {
            Player* target = ObjectAccessor::GetPlayer(*me, _targetGuid);
            // Explodes when it reaches its target, or when the target is gone
            if (!target || !target->IsAlive() || me->IsWithinDist(target, 1.0f))
                Explode();
            else
                _events.Repeat(200ms);
        }
    }

private:
    void RemoveFocusedEnergy()
    {
        if (Player* target = ObjectAccessor::GetPlayer(*me, _targetGuid))
            target->RemoveAurasDueToSpell(SPELL_FOCUSED_ENERGY, me->GetGUID());
    }

    void Explode()
    {
        if (_exploded)
            return;

        _exploded = true;
        RemoveFocusedEnergy();
        me->RemoveAurasDueToSpell(SPELL_ENERGY_VISUAL);
        me->GetMotionMaster()->Clear();
        // Energy of Creation also kills the spark (instakill effect on the caster)
        DoCastSelf(SPELL_ENERGY_OF_CREATION, true);
        me->DespawnOrUnsummon(1s);
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _targetGuid;
    bool _exploded;
};

// 60648 - Ancient Mogu Machine
struct mob_ancient_mogu_machine : public ScriptedAI
{
    mob_ancient_mogu_machine(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _active(false) { }

    void Reset() override
    {
        // Not immune to players: Titan Gas must be able to hit them
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_WOE_MACHINE_ACTIVATE:
                if (_active)
                    return;

                _active = true;
                Talk(EMOTE_MACHINE_ACTIVATE);
                Talk(TALK_MACHINE_ACTIVATE);
                SetCosmeticLightning(true);
                // Heroic: the room is flooded for the whole fight
                _events.ScheduleEvent(EVENT_TITAN_GAS, IsHeroic() ? 100ms : 225000ms);
                break;
            case ACTION_WOE_MACHINE_STOP:
                _active = false;
                _events.Reset();
                me->RemoveAurasDueToSpell(SPELL_TITAN_GAS);
                me->RemoveAurasDueToSpell(SPELL_TITAN_GAS_HEROIC);
                SetCosmeticLightning(false);
                if (_instance)
                {
                    for (uint32 spellId : { SPELL_TITAN_GAS_DAMAGE, SPELL_TITAN_GAS_AURA, SPELL_TITAN_GAS_AURA_2 })
                        _instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
                }
                break;
            default:
                break;
        }
    }

    // Fallback start trigger, inert while an Ancient Control Console exists: no 7.3.5 dump spawns gameobject 211584
    // in Mogu'shan Vaults, so without it the encounter starts when a player reaches the lower level.
    void MoveInLineOfSight(Unit* who) override
    {
        if (_active || !_instance || !who->IsPlayer() || !who->IsAlive() || who->ToPlayer()->IsGameMaster())
            return;

        if (!me->IsWithinDist(who, 40.0f) || std::abs(who->GetPositionZ() - me->GetPositionZ()) > 10.0f)
            return;

        if (GetClosestGameObjectWithEntry(me, GOB_ANCIENT_CONTROL_CONSOLE, 300.0f, false))
            return;

        WoEStartEncounter(_instance, me, who->ToPlayer());
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_active)
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TITAN_GAS:
                    Talk(IsHeroic() ? EMOTE_TITAN_GAS_HEROIC : EMOTE_TITAN_GAS);
                    Talk(TALK_MACHINE_GAS_START);
                    DoCastSelf(IsHeroic() ? SPELL_TITAN_GAS_HEROIC : SPELL_TITAN_GAS, true);
                    if (!IsHeroic())
                    {
                        _events.ScheduleEvent(EVENT_TITAN_GAS_END, 30s);
                        _events.Repeat(210s);
                    }
                    break;
                case EVENT_TITAN_GAS_END:
                    Talk(TALK_MACHINE_GAS_END);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // The central General Purpose Bunny JMF links the alcove bunnies with lightning while the machine runs
    void SetCosmeticLightning(bool apply)
    {
        std::list<Creature*> bunnies;
        GetCreatureListWithEntryInGrid(bunnies, me, NPC_GENERAL_PURPOSE_BUNNY_JMF, 100.0f);

        for (Creature* bunny : bunnies)
        {
            if (!apply)
                bunny->RemoveAurasDueToSpell(SPELL_COSMETIC_LIGHTNING);
            else if (bunny->GetExactDist(WoERoomCenter) < 3.0f)
                bunny->CastSpell(bunny, SPELL_COSMETIC_LIGHTNING, true);
        }
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _active;
};

// 211584 - Ancient Control Console
struct go_ancient_control_console : public GameObjectAI
{
    go_ancient_control_console(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        if (me->HasFlag(GO_FLAG_NOT_SELECTABLE))
            return true;

        if (!WoEStartEncounter(_instance, me, player))
            return true;

        me->SetFlag(GO_FLAG_NOT_SELECTABLE);
        return true;
    }

private:
    InstanceScript* _instance;
};

// 127732 - Cosmetic Lightning Spell
class spell_woe_cosmetic_lightning : public SpellScript
{
    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();

        Unit* caster = GetCaster();
        std::list<Creature*> bunnies;
        caster->GetCreatureListWithEntryInGrid(bunnies, NPC_GENERAL_PURPOSE_BUNNY_JMF, 200.0f);

        for (Creature* bunny : bunnies)
            if (bunny != caster)
                targets.push_back(bunny);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_woe_cosmetic_lightning::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 116550 - Energizing Smash
class spell_woe_energizing_smash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ENERGIZED });
    }

    // 10 yards, plus one yard per Energized stack (the DB2 radius is the whole room)
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float range = 10.0f;
        if (Aura* energized = caster->GetAura(SPELL_ENERGIZED))
            range += energized->GetStackAmount();

        targets.remove_if([caster, range](WorldObject const* target) { return !caster->IsWithinDist(target, range); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_woe_energizing_smash::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_woe_energizing_smash::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 116819 - Magnetic Pull (Qin-xi)
// 117194 - Magnetic Pull (Jan-xi)
class spell_woe_magnetic_pull : public SpellScript
{
    // Only the player Magnetized by this construct is pulled (the DB2 area is 100 yards)
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid const casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || (!unit->HasAura(SPELL_MAGNETIZED_QIN, casterGuid) && !unit->HasAura(SPELL_MAGNETIZED_JAN, casterGuid));
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_woe_magnetic_pull::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_boss_will_of_emperor()
{
    RegisterMogushanVaultCreatureAI(boss_jin_qin_xi);
    RegisterMogushanVaultCreatureAI(mob_woe_add_generic);
    RegisterMogushanVaultCreatureAI(mob_woe_titan_spark);
    RegisterMogushanVaultCreatureAI(mob_ancient_mogu_machine);
    RegisterMogushanVaultGameObjectAI(go_ancient_control_console);
    RegisterSpellScript(spell_woe_cosmetic_lightning);
    RegisterSpellScript(spell_woe_energizing_smash);
    RegisterSpellScript(spell_woe_magnetic_pull);
}
