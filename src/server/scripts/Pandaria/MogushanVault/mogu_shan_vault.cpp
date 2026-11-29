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
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "ThreatManager.h"
#include "WaypointManager.h"
#include "WorldSession.h"
#include <array>

enum MSVTrashSpells
{
    // Cursed Mogu Sculptures and Ghost Essence
    SPELL_SPIRIT_BOLT               = 121224,
    SPELL_GROUND_SLAM               = 121087,
    SPELL_POSE_1                    = 120650,
    SPELL_POSE_2                    = 120613,
    SPELL_STONE                     = 120663,
    SPELL_BRONZE                    = 120661,
    SPELL_GHOST_ESSENCE             = 120764,

    // Petrification
    SPELL_PETRIFIED                 = 125092,
    SPELL_FULLY_PETRIFIED           = 115877,

    // Quilens
    SPELL_MONSTROUS_BITE            = 125096,
    SPELL_SUNDERING_BITE            = 116970,
    SPELL_PROTECTIVE_FRENZY         = 116982,
    SPELL_SHATTERING_STONE          = 116977,
    SPELL_FOCUSED_ASSAULT           = 116990,

    // Zandalari Skullcharger
    SPELL_TROLL_RUSH                = 116606,

    // Spirit Kings pre-event
    SPELL_INACTIVE                  = 118205,
    SPELL_ACTIVATION_VISUAL         = 118212,
    SPELL_CHARGED_SHADOWS           = 117685,
    SPELL_SHADOW_BLAST              = 119365,
    SPELL_ANNIHILATE                = 119521,
    SPELL_COWARDICE                 = 119635,
    SPELL_VOLLEY                    = 119554,
    SPELL_CRUSHING_ATTACKS          = 119514,
    SPELL_SHOOT                     = 119524,
    SPELL_ENRAGE                    = 119629,
    SPELL_REFLECTIVE_SHIELDS        = 119630,

    // Lower vault
    SPELL_FLESH_TO_STONE            = 118552,
    SPELL_STONE_BLOCK               = 118529,
    SPELL_FORCEFUL_SWING            = 126955,
    SPELL_TOUCH_OF_NALAK_SHA        = 126958,
    SPELL_WARDEN_S_FURY             = 126970,
    SPELL_ENHANCED_RECONSTRUCTION   = 126980
};

enum MSVTrashEvents
{
    EVENT_SPIRIT_BOLT               = 1,
    EVENT_GROUND_SLAM,
    EVENT_MONSTROUS_BITE,
    EVENT_QUILEN_PATROL,
    EVENT_SUNDERING_BITE,
    EVENT_SHATTERING_STONE,
    EVENT_FOCUSED_ASSAULT,
    EVENT_TROLL_RUSH,
    EVENT_TROLL_RUSH_END,
    EVENT_INTRO_SPELL_1,
    EVENT_INTRO_SPELL_2,
    EVENT_FLESH_TO_STONE,
    EVENT_STONE_BLOCK,
    EVENT_FORCEFUL_SWING,
    EVENT_TOUCH_OF_NALAK_SHA,
    EVENT_WARDEN_S_FURY,
    EVENT_ENHANCED_RECONSTRUCTION
};

// Actions only used between the creatures of this file (the header uses 1..43)
enum MSVTrashActions
{
    ACTION_ACTIVATE_SCULPTURE       = 100,
    ACTION_INTRO_SHOW               = 101,
    ACTION_INTRO_ACTIVATE           = 102,
    ACTION_INTRO_START              = 103,
    ACTION_INTRO_END                = 104,
    ACTION_INTRO_TRASH_DIED         = 105
};

enum MSVTrashMisc
{
    DISPLAY_INVISIBLE               = 11686,
    DISPLAY_MOUNTED_MOGU_MOUNT      = 41441
};

constexpr float ELEGON_FLOOR_MAX_Z  = 360.0f;   // Mogu'shan Wardens below this height guard Elegon, above it the stairway

namespace
{
Creature* FindCho(Creature* searcher, float range)
{
    Creature* cho = GetClosestCreatureWithEntry(searcher, NPC_LOREWALKER_CHO, range);
    return cho && cho->IsAIEnabled() ? cho : nullptr;
}

void ChoAction(Creature* searcher, float range, int32 action)
{
    if (Creature* cho = FindCho(searcher, range))
        cho->AI()->DoAction(action);
}
}

/*######
## Cursed Mogu Sculptures (Feng's antechamber)
######*/

// 61334 / 61989 - Cursed Mogu Sculpture
// 61334: the pair in front of the Stone Guard exit, woken by the Ghost Essence floating above them.
// 61989: the line of five in front of Feng's room, each wakes up on its own.
struct npc_msv_cursed_mogu_sculpture : public ScriptedAI
{
    npc_msv_cursed_mogu_sculpture(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _activated(false) { }

    void Reset() override
    {
        _events.Reset();
        _activated = false;
        _activatorGUID.Clear();

        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetUninteractible(true);
        me->RemoveAurasDueToSpell(SPELL_GHOST_ESSENCE);

        if (me->GetEntry() == NPC_CURSED_MOGU_SCULPTURE_1)
        {
            me->AddAura(SPELL_POSE_1, me);
            me->AddAura(SPELL_STONE, me);
        }
        else
        {
            me->AddAura(SPELL_POSE_2, me);
            me->AddAura(SPELL_BRONZE, me);
        }
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_activated || !who->IsPlayer() || !who->IsAlive() || who->ToPlayer()->IsGameMaster() || !me->IsWithinDistInMap(who, 15.0f))
            return;

        _activatorGUID = who->GetGUID();

        if (me->GetEntry() == NPC_CURSED_MOGU_SCULPTURE_1)
        {
            Activate();
            return;
        }

        // The Ghost Essence flies into the bronze pair (spell_msv_ghost_essence wakes every sculpture it hits)
        if (Creature* ghostEssence = GetGhostEssence())
        {
            if (ghostEssence->IsAlive() && !ghostEssence->HasUnitState(UNIT_STATE_CASTING))
                ghostEssence->CastSpell(ghostEssence, SPELL_GHOST_ESSENCE, false);
        }
        else
            Activate();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_ACTIVATE_SCULPTURE && !_activated)
            Activate();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPIRIT_BOLT, 15s);
        _events.ScheduleEvent(EVENT_GROUND_SLAM, 25s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Lorewalker Cho waits in front of each group until it is cleared
        if (!GetClosestCreatureWithEntry(me, me->GetEntry(), 50.0f))
            ChoAction(me, 100.0f, ACTION_CONTINUE_ESCORT);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SPIRIT_BOLT:
                    DoCastSelf(SPELL_SPIRIT_BOLT);
                    _events.Repeat(15s);
                    break;
                case EVENT_GROUND_SLAM:
                    DoCastVictim(SPELL_GROUND_SLAM);
                    _events.Repeat(25s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    Creature* GetGhostEssence() const
    {
        return _instance ? ObjectAccessor::GetCreature(*me, _instance->GetGuidData(NPC_GHOST_ESSENCE)) : nullptr;
    }

    void Activate()
    {
        _activated = true;

        me->RemoveAurasDueToSpell(SPELL_POSE_1);
        me->RemoveAurasDueToSpell(SPELL_POSE_2);
        me->RemoveAurasDueToSpell(SPELL_STONE);
        me->RemoveAurasDueToSpell(SPELL_BRONZE);
        me->SetUninteractible(false);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);

        Unit* target = ObjectAccessor::GetPlayer(*me, _activatorGUID);
        if (!target || !target->IsAlive())
            target = me->SelectNearestPlayer(40.0f);

        if (target)
            AttackStart(target);
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _activatorGUID;
    bool _activated;
};

// 120764 - Ghost Essence
class spell_msv_ghost_essence : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Creature* target = GetHitCreature())
            if (target->IsAIEnabled())
                target->AI()->DoAction(ACTION_ACTIVATE_SCULPTURE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_msv_ghost_essence::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 125092 - Petrification
class spell_msv_petrification : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FULLY_PETRIFIED });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // 100 stacks (the aura's maximum) turn the target to stone
        if (GetStackAmount() >= 100)
            GetTarget()->CastSpell(GetTarget(), SPELL_FULLY_PETRIFIED, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_msv_petrification::AfterApply, EFFECT_0, SPELL_AURA_MOD_DECREASE_SPEED,
            AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

/*######
## Quilens
######*/

// 64183 - Enormous Stone Quilen
// Patrols back and forth along the hall in front of the Stone Guard
struct npc_msv_enormous_stone_quilen : public ScriptedAI
{
    npc_msv_enormous_stone_quilen(Creature* creature) : ScriptedAI(creature), _nextPoint(POINT_SOUTH) { }

    enum Points
    {
        POINT_SOUTH = 1,
        POINT_NORTH = 2
    };

    void Reset() override
    {
        _events.Reset();
    }

    void JustAppeared() override
    {
        StartPatrol();
    }

    void JustReachedHome() override
    {
        StartPatrol();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || me->IsEngaged())
            return;

        _nextPoint = pointId == POINT_SOUTH ? POINT_NORTH : POINT_SOUTH;
        _events.ScheduleEvent(EVENT_QUILEN_PATROL, 500ms);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        me->SetWalk(false);
        _events.ScheduleEvent(EVENT_MONSTROUS_BITE, 3s, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (!me->IsEngaged())
        {
            if (_events.ExecuteEvent() == EVENT_QUILEN_PATROL)
                MoveToNextPoint();
            return;
        }

        if (!UpdateVictim())
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_MONSTROUS_BITE)
            {
                DoCastVictim(SPELL_MONSTROUS_BITE, true);
                _events.Repeat(6s, 8s);
            }
        }
    }

private:
    void StartPatrol()
    {
        // The western quilen starts towards the south end, the eastern one towards the north end
        _nextPoint = me->GetHomePosition().GetPositionX() > 3900.0f ? POINT_NORTH : POINT_SOUTH;
        MoveToNextPoint();
    }

    void MoveToNextPoint()
    {
        me->SetWalk(true);
        me->GetMotionMaster()->MovePoint(_nextPoint, me->GetPositionX(), _nextPoint == POINT_SOUTH ? 1170.0f : 1240.0f, me->GetPositionZ());
    }

    EventMap _events;
    uint32 _nextPoint;
};

// 60576 - Stone Quilen
struct npc_msv_stone_quilen : public ScriptedAI
{
    npc_msv_stone_quilen(Creature* creature) : ScriptedAI(creature), _frenzied(false) { }

    void Reset() override
    {
        _events.Reset();
        _frenzied = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SUNDERING_BITE, 5s, 6s);
        _events.ScheduleEvent(EVENT_SHATTERING_STONE, 10s, 12s);
        _events.ScheduleEvent(EVENT_FOCUSED_ASSAULT, 500ms, 5s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_frenzied && me->HealthBelowPctDamaged(10, damage))
        {
            _frenzied = true;
            DoCastSelf(SPELL_PROTECTIVE_FRENZY, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUNDERING_BITE:
                    DoCastVictim(SPELL_SUNDERING_BITE, true);
                    _events.Repeat(5s, 6s);
                    break;
                case EVENT_SHATTERING_STONE:
                    DoCastSelf(SPELL_SHATTERING_STONE, true);
                    _events.Repeat(10s, 12s);
                    break;
                case EVENT_FOCUSED_ASSAULT:
                    DoCastSelf(SPELL_FOCUSED_ASSAULT, true);
                    _events.Repeat(8s, 12s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _frenzied;
};

/*######
## Zandalari Skullcharger (Gara'jal's antechamber)
######*/

// 60375 - Zandalari Skullcharger
struct npc_msv_zandalari_skullcharger : public ScriptedAI
{
    npc_msv_zandalari_skullcharger(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        ChoAction(me, 150.0f, ACTION_SAY_ZANDALARI_BEGIN);
        _events.ScheduleEvent(EVENT_TROLL_RUSH, 5s, 6s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ChoAction(me, 150.0f, ACTION_CONTINUE_ESCORT);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TROLL_RUSH:
                    // Runs a random enemy down for the 10 seconds the charge lasts
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    {
                        DoCast(target, SPELL_TROLL_RUSH, true);
                        me->GetThreatManager().FixateTarget(target);
                        _events.ScheduleEvent(EVENT_TROLL_RUSH_END, 10s);
                    }
                    _events.Repeat(12s, 15s);
                    break;
                case EVENT_TROLL_RUSH_END:
                    me->GetThreatManager().ClearFixate();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

/*######
## Spirit Kings pre-event: ghosts of the four kings and their armies
######*/

struct SpiritKingsIntroWave
{
    uint32 TrashEntry;
    uint32 KingEntry;
};

// In the order Lorewalker Cho reads them out (his texts 14..17)
std::array<SpiritKingsIntroWave, 4> const SpiritKingsIntroWaves =
{ {
    { NPC_SORCERER_MOGU,    MOB_ZIAN    },
    { NPC_MOUNTED_MOGU,     MOB_QIANG   },
    { NPC_MOGU_ARCHER,      MOB_SUBETAI },
    { NPC_KINGSGUARD,       MOB_MENG    }
} };

constexpr float SPIRIT_KINGS_INTRO_RANGE = 200.0f;

// 61250 - Sorcerer Mogu, 61341 - Mounted Mogu, 61345 - Mogu Archer, 61347 - Kingsguard
// 61421 - Zian of the Endless Shadow, 61423 - Qiang the Merciless, 61427 - Subetai the Swift, 61429 - Meng the Demented
// Hidden until Lorewalker Cho reads the kings' history; each king's image stays untargetable and casts while its army fights.
struct npc_msv_spirit_kings_intro : public ScriptedAI
{
    npc_msv_spirit_kings_intro(Creature* creature) : ScriptedAI(creature), _active(false) { }

    void Reset() override
    {
        _events.Reset();
        _active = false;

        SetCombatMovement(true);
        me->SetDisplayId(DISPLAY_INVISIBLE);
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
        me->LoadEquipment(0, true);
        if (me->GetEntry() == NPC_MOUNTED_MOGU)
            me->Dismount();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_INTRO_SHOW:
                me->SetDisplayId(me->GetNativeDisplayId());
                me->LoadEquipment(1, true);
                if (me->GetEntry() == NPC_MOUNTED_MOGU)
                    me->Mount(DISPLAY_MOUNTED_MOGU_MOUNT);
                me->AddAura(SPELL_INACTIVE, me);
                break;
            case ACTION_INTRO_ACTIVATE:
                me->AddAura(SPELL_ACTIVATION_VISUAL, me);
                break;
            case ACTION_INTRO_START:
                Start();
                break;
            case ACTION_INTRO_END:
                _active = false;
                me->DespawnOrUnsummon();
                break;
            default:
                break;
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // The raid wiped or ran away: Cho puts the whole pre-event back
        if (_active)
        {
            _active = false;
            ChoAction(me, SPIRIT_KINGS_INTRO_RANGE, ACTION_EVENT_WIPE);
        }

        ScriptedAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _active = false;
        if (!IsKing())
            ChoAction(me, SPIRIT_KINGS_INTRO_RANGE, ACTION_INTRO_TRASH_DIED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INTRO_SPELL_1:
                    CastFirstSpell();
                    break;
                case EVENT_INTRO_SPELL_2:
                    DoCastSelf(SPELL_REFLECTIVE_SHIELDS);
                    _events.Repeat(40s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool IsKing() const
    {
        switch (me->GetEntry())
        {
            case MOB_ZIAN:
            case MOB_QIANG:
            case MOB_SUBETAI:
            case MOB_MENG:
                return true;
            default:
                return false;
        }
    }

    void Start()
    {
        _active = true;

        me->RemoveAurasDueToSpell(SPELL_INACTIVE);
        me->RemoveAurasDueToSpell(SPELL_ACTIVATION_VISUAL);
        me->RemoveUnitFlag(UNIT_FLAG_STUNNED);
        me->SetReactState(REACT_AGGRESSIVE);

        // The kings' images cannot be fought: they stay on the dais and cast while their army attacks
        if (IsKing())
            SetCombatMovement(false);
        else
            me->SetUninteractible(false);

        DoZoneInCombat();

        switch (me->GetEntry())
        {
            case NPC_SORCERER_MOGU:
                _events.ScheduleEvent(EVENT_INTRO_SPELL_1, 5s);
                break;
            case NPC_MOUNTED_MOGU:
            case NPC_MOGU_ARCHER:
                _events.ScheduleEvent(EVENT_INTRO_SPELL_1, 5s, 12s);
                break;
            case NPC_KINGSGUARD:
                _events.ScheduleEvent(EVENT_INTRO_SPELL_1, 5s, 12s);
                _events.ScheduleEvent(EVENT_INTRO_SPELL_2, 15s, 20s);
                break;
            case MOB_MENG:
                _events.ScheduleEvent(EVENT_INTRO_SPELL_1, 25s);
                break;
            default:
                _events.ScheduleEvent(EVENT_INTRO_SPELL_1, 5s, 15s);
                break;
        }
    }

    void CastFirstSpell()
    {
        switch (me->GetEntry())
        {
            case NPC_SORCERER_MOGU:
                DoCastVictim(SPELL_SHADOW_BLAST);
                _events.Repeat(8s, 17s);
                break;
            case NPC_MOUNTED_MOGU:
                DoCastSelf(SPELL_CRUSHING_ATTACKS);
                _events.Repeat(25s);
                break;
            case NPC_MOGU_ARCHER:
                DoCastVictim(SPELL_SHOOT);
                _events.Repeat(25s);
                break;
            case NPC_KINGSGUARD:
                DoCastSelf(SPELL_ENRAGE);
                _events.Repeat(25s);
                break;
            case MOB_ZIAN:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_CHARGED_SHADOWS);
                _events.Repeat(5s, 12s);
                break;
            case MOB_QIANG:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_ANNIHILATE);
                _events.Repeat(10s, 20s);
                break;
            case MOB_SUBETAI:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_VOLLEY);
                _events.Repeat(10s, 20s);
                break;
            case MOB_MENG:
                DoCastSelf(SPELL_COWARDICE);
                _events.Repeat(25s);
                break;
            default:
                break;
        }
    }

    EventMap _events;
    bool _active;
};

/*######
## Lorewalker Cho
######*/

enum LorewalkerChoTexts
{
    TALK_CHO_INTRO                  = 0,    // first sight of the raid at the entrance
    TALK_CHO_ENTRANCE               = 1,
    TALK_CHO_STONE_GUARD            = 2,    // waiting for the Stone Guard
    // 3: not used
    TALK_CHO_STONE_GUARD_DONE       = 4,
    TALK_CHO_STONE_GUARD_EXIT       = 5,
    TALK_CHO_SCULPTURES_DONE        = 6,
    TALK_CHO_SCULPTURE_LINE_DONE    = 7,
    TALK_CHO_FENG                   = 8,    // waiting for Feng
    TALK_CHO_FENG_DONE              = 9,    // said by boss_feng
    TALK_CHO_FENG_AFTER             = 10,
    TALK_CHO_ZANDALARI_ENGAGE       = 11,
    TALK_CHO_ZANDALARI_DONE         = 12,
    TALK_CHO_SPIRIT_KINGS           = 13,
    TALK_CHO_ZIAN                   = 14,   // 14..17: one per pre-event wave
    TALK_CHO_PASSAGE                = 18,
    TALK_CHO_DUST                   = 19,
    TALK_CHO_SECRET_KEEPERS         = 20,
    TALK_CHO_SECRET_KEEPERS_ENGAGE  = 21,
    TALK_CHO_SECRET_KEEPERS_DONE    = 22,
    TALK_CHO_ELEGON_TRASH           = 23,
    TALK_CHO_ELEGON_ROOM            = 24,
    TALK_CHO_ELEGON_CONSOLE         = 25,
    TALK_CHO_ELEGON_INTRO           = 26,
    // 27, 28: Elegon engaged / defeated, said by boss_elegon
    TALK_CHO_DISCS_FIRST            = 29,   // 29..33 after Elegon
    TALK_CHO_MACHINE_FIRST          = 34,   // 34..38 in front of the Will of the Emperor
    TALK_CHO_WILL_OF_EMPEROR        = 39,
    TALK_CHO_EPILOGUE_FIRST         = 40    // 40..41 after the Will of the Emperor
};

enum LorewalkerChoEvents
{
    EVENT_CHO_CHECK_STOP            = 1,
    EVENT_CHO_START_WAVE            = 2,
    EVENT_CHO_SAY                   = 100   // + text group
};

enum LorewalkerChoMisc
{
    BROADCAST_GOSSIP_SPIRIT_KINGS   = 60726,    // "What are you waiting for? Let's go investigate!"
    BROADCAST_GOSSIP_ELEGON         = 65978,    // "Go ahead and turn this thing on."

    GOSSIP_ACTION_SPIRIT_KINGS      = GOSSIP_ACTION_INFO_DEF + 1,
    GOSSIP_ACTION_ELEGON            = GOSSIP_ACTION_INFO_DEF + 2
};

// Each leg of the walk through the vault is its own waypoint path: PATH_LOREWALKER_CHO + the stop it ends at
constexpr uint32 PATH_LOREWALKER_CHO = 6134800;

// The places where Cho stops and waits, in walking order
enum LorewalkerChoStops : uint8
{
    STOP_NONE                       = 0,    // spawn point at the entrance
    STOP_STONE_GUARD                = 1,    // inside the Stone Guard room, until the encounter is done
    STOP_CURSED_SCULPTURES          = 2,    // before the bronze pair of Cursed Mogu Sculptures
    STOP_SCULPTURE_LINE             = 3,    // before the line of five sculptures (3964.5, 1341.5, 461.5)
    STOP_FENG                       = 4,    // Feng's door (3995, 1340, 461.5), boss_feng checks this spot
    STOP_ZANDALARI                  = 5,    // Gara'jal's antechamber (4128.93, 1351.51, 461.886)
    STOP_GARAJAL                    = 6,    // until Gara'jal is done
    STOP_SPIRIT_KINGS_GOSSIP        = 7,    // gossip to start the pre-event (4293, 1533)
    STOP_SPIRIT_KINGS               = 8,    // watching the pre-event and the Spirit Kings
    STOP_SECRET_KEEPERS             = 9,    // downstairs, Mogu'shan Secret-Keepers
    STOP_STAIRWAY_WARDENS           = 10,   // Mogu'shan Wardens in the stairway to Elegon
    STOP_ELEGON_TRASH               = 11,   // guardians of Elegon's console
    STOP_ELEGON_CONSOLE             = 12,   // gossip to turn the console on (4022.5, 1859.5)
    STOP_ELEGON_HIDE                = 13,   // watches Elegon from a safe spot
    STOP_WOE_KEEPERS                = 14,   // Secret-Keepers before the Will of the Emperor
    STOP_WILL_OF_THE_EMPEROR        = 15    // final spot, comments the machine
};

// 61348 - Lorewalker Cho
// Walks the raid stop by stop. At every stop he waits until the encounter or trash pack ahead is cleared; the condition is
// polled, so it does not matter which script (or whether any) tells him to go on.
struct npc_msv_lorewalker_cho : public ScriptedAI
{
    npc_msv_lorewalker_cho(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        Initialize();
    }

    void Initialize()
    {
        _events.Reset();
        _stop = STOP_NONE;
        _moving = false;
        _waited = false;
        _introSaid = false;
        _fengFought = false;
        _zandalariEngageSaid = false;
        _keeperEngageSaid = false;
        _spiritKingsRequested = false;
        _introEventInProgress = false;
        _introEventNeedsRestart = false;
        _introWave = 0;
        _introSpawnIds.clear();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        Initialize();
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_introSaid || !_instance || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || !me->IsWithinDistInMap(who, 50.0f))
            return;

        _introSaid = true;
        Talk(TALK_CHO_INTRO);
        MoveToStop(STOP_STONE_GUARD);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (_moving && pathId == PATH_LOREWALKER_CHO + uint32(_stop))
            Arrive();
    }

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);

        if (CanStartSpiritKingsIntro())
            AddGossipItemFor(player, GossipOptionNpc::None, GetBroadcastText(player, BROADCAST_GOSSIP_SPIRIT_KINGS), GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_SPIRIT_KINGS);

        if (CanActivateElegonConsole())
            AddGossipItemFor(player, GossipOptionNpc::None, GetBroadcastText(player, BROADCAST_GOSSIP_ELEGON), GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_ELEGON);

        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me);
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 const action = GetGossipActionFor(player, gossipListId);
        CloseGossipMenuFor(player);

        if (action == GOSSIP_ACTION_SPIRIT_KINGS && CanStartSpiritKingsIntro())
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            if (_stop == STOP_SPIRIT_KINGS)
                StartIntroEvent();  // restart after a wipe, Cho is already in place
            else
            {
                _spiritKingsRequested = true;
                CheckStop();
            }
        }
        else if (action == GOSSIP_ACTION_ELEGON && CanActivateElegonConsole())
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            DoAction(ACTION_ELEGON_GOB_ACTIVATION);
        }

        return true;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CONTINUE_ESCORT:
            case ACTION_RUN:
            case ACTION_OPEN_STONEGUARD_DOOR:
            case ACTION_SAY_ZANDALARI_DEATH:
            case ACTION_KEEPER_DIED:
                CheckStop();
                break;
            case ACTION_SAY_ZANDALARI_BEGIN:
                if (!_zandalariEngageSaid)
                {
                    _zandalariEngageSaid = true;
                    Talk(TALK_CHO_ZANDALARI_ENGAGE);
                }
                break;
            case ACTION_KEEPER_ENTER_COMBAT:
                if (!_keeperEngageSaid)
                {
                    _keeperEngageSaid = true;
                    Talk(TALK_CHO_SECRET_KEEPERS_ENGAGE);
                }
                break;
            case ACTION_ELEGON_GOB_ACTIVATION:
                ActivateElegonConsole();
                break;
            case ACTION_TALK_WILL_OF_EMPEROR:
                Talk(TALK_CHO_WILL_OF_EMPEROR);
                break;
            case ACTION_EMPERORS_DEATH:
                ScheduleSay(TALK_CHO_EPILOGUE_FIRST, 1s);
                ScheduleSay(TALK_CHO_EPILOGUE_FIRST + 1, 11s);
                break;
            case ACTION_INTRO_TRASH_DIED:
                CheckIntroWave();
                break;
            case ACTION_EVENT_WIPE:
                ResetIntroEvent();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHO_CHECK_STOP:
                    UpdateWaiting();
                    CheckStop();
                    if (!_moving && _stop != STOP_WILL_OF_THE_EMPEROR)
                        _events.Repeat(1s);
                    break;
                case EVENT_CHO_START_WAVE:
                    StartIntroWave();
                    break;
                default:
                    if (eventId >= EVENT_CHO_SAY)
                        Talk(uint8(eventId - EVENT_CHO_SAY));
                    break;
            }
        }
    }

private:
    static std::string GetBroadcastText(Player const* player, uint32 broadcastTextId)
    {
        BroadcastTextEntry const* broadcastText = sBroadcastTextStore.LookupEntry(broadcastTextId);
        if (!broadcastText)
            return "";

        return DB2Manager::GetBroadcastTextValue(broadcastText, player->GetSession()->GetSessionDbcLocale(), player->GetGender());
    }

    void ScheduleSay(uint8 group, Milliseconds delay)
    {
        _events.ScheduleEvent(EVENT_CHO_SAY + group, delay);
    }

    EncounterState GetState(uint32 bossId) const
    {
        return _instance->GetBossState(bossId);
    }

    bool HasAlive(std::initializer_list<uint32> entries, float range, float minZ = -100000.0f, float maxZ = 100000.0f) const
    {
        for (uint32 entry : entries)
        {
            std::list<Creature*> creatures;
            me->GetCreatureListWithEntryInGrid(creatures, entry, range);
            for (Creature* creature : creatures)
                if (creature->IsAlive() && creature->GetPositionZ() >= minZ && creature->GetPositionZ() < maxZ)
                    return true;
        }

        return false;
    }

    bool IsSpiritKingsIntroPending() const
    {
        return HasAlive({ MOB_MENG }, SPIRIT_KINGS_INTRO_RANGE);
    }

    bool IsStopCleared() const
    {
        switch (_stop)
        {
            case STOP_STONE_GUARD:
                return GetState(DATA_STONE_GUARD) == DONE;
            case STOP_CURSED_SCULPTURES:
                return !HasAlive({ NPC_CURSED_MOGU_SCULPTURE_2 }, 100.0f);
            case STOP_SCULPTURE_LINE:
                return !HasAlive({ NPC_CURSED_MOGU_SCULPTURE_1 }, 60.0f);
            case STOP_FENG:
                return GetState(DATA_FENG) == DONE;
            case STOP_ZANDALARI:
                return !HasAlive({ NPC_ZANDALARI_SKULLCHARGER, NPC_ZANDALARI_INFILTRATOR, NPC_ZANDALARI_FIREDANCER }, 100.0f);
            case STOP_GARAJAL:
                return GetState(DATA_GARAJAL) == DONE;
            case STOP_SPIRIT_KINGS_GOSSIP:
                return _spiritKingsRequested || !IsSpiritKingsIntroPending();
            case STOP_SPIRIT_KINGS:
                return GetState(DATA_SPIRIT_KINGS) == DONE && !_introEventInProgress;
            case STOP_SECRET_KEEPERS:
            case STOP_WOE_KEEPERS:
                return !HasAlive({ NPC_MOGU_SECRET_KEEPER }, 50.0f);
            case STOP_STAIRWAY_WARDENS:
                return !HasAlive({ NPC_MOGUSHAN_WARDEN, NPC_MOGUSHAN_WARDEN_2 }, 100.0f, ELEGON_FLOOR_MAX_Z);
            case STOP_ELEGON_TRASH:
                return !HasAlive({ NPC_MOGUSHAN_ENGINE_KEEPER, NPC_MOGUSHAN_ARCANIST, NPC_MOGUSHAN_WARDEN, NPC_MOGUSHAN_WARDEN_2 }, 300.0f);
            case STOP_ELEGON_CONSOLE:
                return GetState(DATA_ELEGON) == IN_PROGRESS || GetState(DATA_ELEGON) == DONE;
            case STOP_ELEGON_HIDE:
                return GetState(DATA_ELEGON) == DONE;
            default:
                return false;
        }
    }

    void MoveToStop(LorewalkerChoStops stop)
    {
        _stop = stop;
        _moving = true;
        _waited = false;

        switch (stop)
        {
            case STOP_STONE_GUARD:
                if (GetState(DATA_STONE_GUARD) != DONE)
                    ScheduleSay(TALK_CHO_ENTRANCE, 6s);
                break;
            case STOP_ELEGON_CONSOLE:
                if (GetState(DATA_ELEGON) != DONE)
                    Talk(TALK_CHO_ELEGON_ROOM);
                break;
            default:
                break;
        }

        uint32 const pathId = PATH_LOREWALKER_CHO + uint32(stop);
        if (!sWaypointMgr->GetPath(pathId))
        {
            // No movement data for this leg: Cho keeps his place, but the escort logic goes on
            TC_LOG_ERROR("scripts", "npc_msv_lorewalker_cho: waypoint path {} (leg to stop {}) is missing, {} stays where he is",
                pathId, uint32(stop), me->GetGUID().ToString());
            Arrive();
            return;
        }

        // He walks into the vault and runs from the Stone Guard on
        me->GetMotionMaster()->MovePath(pathId, false, {}, {},
            stop == STOP_STONE_GUARD ? MovementWalkRunSpeedSelectionMode::ForceWalk : MovementWalkRunSpeedSelectionMode::ForceRun);
    }

    void Arrive()
    {
        _moving = false;
        bool const cleared = IsStopCleared();

        switch (_stop)
        {
            case STOP_STONE_GUARD:
                if (!cleared)
                    Talk(TALK_CHO_STONE_GUARD);
                break;
            case STOP_FENG:
                if (!cleared)
                    Talk(TALK_CHO_FENG);
                break;
            case STOP_ZANDALARI:
                if (_fengFought)
                    Talk(TALK_CHO_FENG_AFTER);
                break;
            case STOP_SPIRIT_KINGS_GOSSIP:
                if (!cleared)
                {
                    me->SetFacingTo(4.68f);
                    me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                }
                break;
            case STOP_SPIRIT_KINGS:
            {
                bool const introPending = IsSpiritKingsIntroPending();
                if (introPending || GetState(DATA_SPIRIT_KINGS) != DONE)
                {
                    me->SetFacingTo(1.51f);
                    Talk(TALK_CHO_SPIRIT_KINGS);
                    if (introPending)
                        StartIntroEvent();
                }
                break;
            }
            case STOP_SECRET_KEEPERS:
                if (!cleared)
                    Talk(TALK_CHO_SECRET_KEEPERS);
                break;
            case STOP_ELEGON_TRASH:
                if (!cleared)
                    Talk(TALK_CHO_ELEGON_TRASH);
                break;
            case STOP_ELEGON_CONSOLE:
                if (!cleared)
                    me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                break;
            case STOP_WILL_OF_THE_EMPEROR:
                if (GetState(DATA_WILL_OF_EMPEROR) != DONE)
                    for (uint8 i = 0; i < 5; ++i)
                        ScheduleSay(TALK_CHO_MACHINE_FIRST + i, Milliseconds(1000 + i * 10000));
                return; // end of the walk
            default:
                break;
        }

        if (IsStopCleared())
        {
            Depart();
            return;
        }

        _waited = true;
        _events.RescheduleEvent(EVENT_CHO_CHECK_STOP, 1s);
    }

    // Things that can change while Cho waits at a stop
    void UpdateWaiting()
    {
        if (_moving || _stop != STOP_ELEGON_HIDE)
            return;

        // Elegon reset: the console can be turned on again from here
        if (CanActivateElegonConsole())
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        else
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void CheckStop()
    {
        if (_moving || _stop == STOP_NONE || _stop == STOP_WILL_OF_THE_EMPEROR || !IsStopCleared())
            return;

        Depart();
    }

    void Depart()
    {
        _events.CancelEvent(EVENT_CHO_CHECK_STOP);

        switch (_stop)
        {
            case STOP_STONE_GUARD:
                if (_waited)
                {
                    Talk(TALK_CHO_STONE_GUARD_DONE);
                    ScheduleSay(TALK_CHO_STONE_GUARD_EXIT, 8s);
                }
                break;
            case STOP_CURSED_SCULPTURES:
                if (_waited)
                    Talk(TALK_CHO_SCULPTURES_DONE);
                break;
            case STOP_SCULPTURE_LINE:
                if (_waited)
                    Talk(TALK_CHO_SCULPTURE_LINE_DONE);
                break;
            case STOP_FENG:
                // boss_feng says TALK_CHO_FENG_DONE when it dies
                _fengFought = _waited;
                break;
            case STOP_ZANDALARI:
                if (_waited)
                    Talk(TALK_CHO_ZANDALARI_DONE);
                break;
            case STOP_SPIRIT_KINGS_GOSSIP:
            case STOP_ELEGON_CONSOLE:
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                break;
            case STOP_SPIRIT_KINGS:
                if (_waited)
                {
                    Talk(TALK_CHO_PASSAGE);
                    if (GetState(DATA_ELEGON) != DONE)
                        ScheduleSay(TALK_CHO_DUST, 10s);
                }
                break;
            case STOP_SECRET_KEEPERS:
                if (_waited)
                    Talk(TALK_CHO_SECRET_KEEPERS_DONE);
                break;
            case STOP_ELEGON_HIDE:
                // boss_elegon says its death line first
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                if (_waited)
                {
                    ScheduleSay(TALK_CHO_DISCS_FIRST, 6s);
                    ScheduleSay(TALK_CHO_DISCS_FIRST + 1, 10s);
                    ScheduleSay(TALK_CHO_DISCS_FIRST + 2, 15s);
                    ScheduleSay(TALK_CHO_DISCS_FIRST + 3, 19s);
                    ScheduleSay(TALK_CHO_DISCS_FIRST + 4, 26s);
                }
                break;
            default:
                break;
        }

        if (_stop < STOP_WILL_OF_THE_EMPEROR)
            MoveToStop(LorewalkerChoStops(_stop + 1));
    }

    bool CanStartSpiritKingsIntro() const
    {
        if (_moving || _introEventInProgress)
            return false;

        if (_stop == STOP_SPIRIT_KINGS_GOSSIP)
            return !_spiritKingsRequested && IsSpiritKingsIntroPending();

        return _stop == STOP_SPIRIT_KINGS && _introEventNeedsRestart && IsSpiritKingsIntroPending();
    }

    bool CanActivateElegonConsole() const
    {
        if (_moving || (_stop != STOP_ELEGON_CONSOLE && _stop != STOP_ELEGON_HIDE))
            return false;

        return GetState(DATA_ELEGON) != IN_PROGRESS && GetState(DATA_ELEGON) != DONE;
    }

    void ActivateElegonConsole()
    {
        if (!_instance->CheckRequiredBosses(DATA_ELEGON))
            return;

        GameObject* console = ObjectAccessor::GetGameObject(*me, _instance->GetGuidData(GOB_CELESTIAL_COMMAND));
        if (!console || console->GetGoState() != GO_STATE_READY)
            return;

        Talk(TALK_CHO_ELEGON_CONSOLE);
        ScheduleSay(TALK_CHO_ELEGON_INTRO, 8s);

        console->Use(me);
        console->SetFlag(GO_FLAG_NOT_SELECTABLE);
    }

    // Spirit Kings pre-event

    void StartIntroEvent()
    {
        _introEventInProgress = true;
        _introEventNeedsRestart = false;
        _introSpawnIds.clear();

        for (SpiritKingsIntroWave const& wave : SpiritKingsIntroWaves)
        {
            for (uint32 entry : { wave.TrashEntry, wave.KingEntry })
            {
                std::list<Creature*> creatures;
                me->GetCreatureListWithEntryInGrid(creatures, entry, SPIRIT_KINGS_INTRO_RANGE);
                for (Creature* creature : creatures)
                {
                    if (!creature->IsAlive())
                        continue;

                    _introSpawnIds.push_back(creature->GetSpawnId());
                    if (creature->IsAIEnabled())
                        creature->AI()->DoAction(ACTION_INTRO_SHOW);
                }
            }
        }

        PrepareIntroWave(0);
    }

    void DoIntroWaveAction(uint8 waveIndex, int32 action, bool includeTrash)
    {
        SpiritKingsIntroWave const& wave = SpiritKingsIntroWaves[waveIndex];

        if (includeTrash)
        {
            std::list<Creature*> trash;
            me->GetCreatureListWithEntryInGrid(trash, wave.TrashEntry, SPIRIT_KINGS_INTRO_RANGE);
            for (Creature* creature : trash)
                if (creature->IsAlive() && creature->IsAIEnabled())
                    creature->AI()->DoAction(action);
        }

        if (Creature* king = GetClosestCreatureWithEntry(me, wave.KingEntry, SPIRIT_KINGS_INTRO_RANGE))
            if (king->IsAIEnabled())
                king->AI()->DoAction(action);
    }

    void PrepareIntroWave(uint8 waveIndex)
    {
        _introWave = waveIndex;
        DoIntroWaveAction(waveIndex, ACTION_INTRO_ACTIVATE, true);
        Talk(TALK_CHO_ZIAN + waveIndex);
        _events.ScheduleEvent(EVENT_CHO_START_WAVE, waveIndex == 0 ? 4s : 5s);
    }

    void StartIntroWave()
    {
        if (!_introEventInProgress)
            return;

        DoIntroWaveAction(_introWave, ACTION_INTRO_START, true);
        CheckIntroWave();   // a wave without any living soldier ends at once
    }

    void CheckIntroWave()
    {
        if (!_introEventInProgress || _events.GetTimeUntilEvent(EVENT_CHO_START_WAVE) != Milliseconds::max())
            return;

        if (HasAlive({ SpiritKingsIntroWaves[_introWave].TrashEntry }, SPIRIT_KINGS_INTRO_RANGE))
            return;

        // The king's image fades with its army
        DoIntroWaveAction(_introWave, ACTION_INTRO_END, false);

        if (_introWave + 1u < SpiritKingsIntroWaves.size())
            PrepareIntroWave(_introWave + 1);
        else
        {
            _introEventInProgress = false;
            _introSpawnIds.clear();
            CheckStop();
        }
    }

    void ResetIntroEvent()
    {
        if (!_introEventInProgress)
            return;

        _introEventInProgress = false;
        _introEventNeedsRestart = true;
        _events.CancelEvent(EVENT_CHO_START_WAVE);

        // Everything comes back hidden in a few seconds, then the raid can ask Cho to start over
        Map* map = me->GetMap();
        for (ObjectGuid::LowType spawnId : _introSpawnIds)
        {
            if (Creature* creature = map->GetCreatureBySpawnId(spawnId))
                creature->DespawnOrUnsummon(1s, 3s);  // delayed: the caller may be the creature itself, still evading
            else
                map->Respawn(SPAWN_TYPE_CREATURE, spawnId);
        }
        _introSpawnIds.clear();

        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    InstanceScript* _instance;
    EventMap _events;

    LorewalkerChoStops _stop;
    bool _moving;
    bool _waited;
    bool _introSaid;
    bool _fengFought;
    bool _zandalariEngageSaid;
    bool _keeperEngageSaid;
    bool _spiritKingsRequested;

    bool _introEventInProgress;
    bool _introEventNeedsRestart;
    uint8 _introWave;
    std::vector<ObjectGuid::LowType> _introSpawnIds;
};

/*######
## Lower vault: Secret-Keepers, Wardens, Engine Keeper
######*/

// 61131 - Mogu'shan Secret-Keeper
struct npc_msv_mogu_secret_keeper : public ScriptedAI
{
    npc_msv_mogu_secret_keeper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        ChoAction(me, 60.0f, ACTION_KEEPER_ENTER_COMBAT);
        _events.ScheduleEvent(EVENT_FLESH_TO_STONE, 5s, 12s);
        _events.ScheduleEvent(EVENT_STONE_BLOCK, 15s, 20s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ChoAction(me, 60.0f, ACTION_KEEPER_DIED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FLESH_TO_STONE:
                    DoCastVictim(SPELL_FLESH_TO_STONE);
                    _events.Repeat(25s);
                    break;
                case EVENT_STONE_BLOCK:
                    DoCastVictim(SPELL_STONE_BLOCK);
                    _events.Repeat(40s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 64061 / 64947 - Mogu'shan Warden, 64063 - Mogu'shan Arcanist
struct npc_msv_mogu_warden : public ScriptedAI
{
    npc_msv_mogu_warden(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // The Arcanist has no ability of its own
        if (me->GetEntry() == NPC_MOGUSHAN_ARCANIST)
            return;

        _events.ScheduleEvent(EVENT_FORCEFUL_SWING, 5s, 12s);
        _events.ScheduleEvent(EVENT_TOUCH_OF_NALAK_SHA, 15s, 20s);
        _events.ScheduleEvent(EVENT_WARDEN_S_FURY, 22s, 28s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ChoAction(me, 300.0f, ACTION_CONTINUE_ESCORT);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FORCEFUL_SWING:
                    DoCastVictim(SPELL_FORCEFUL_SWING);
                    _events.Repeat(30s);
                    break;
                case EVENT_TOUCH_OF_NALAK_SHA:
                    DoCastSelf(SPELL_TOUCH_OF_NALAK_SHA);
                    _events.Repeat(30s);
                    break;
                case EVENT_WARDEN_S_FURY:
                    DoCastSelf(SPELL_WARDEN_S_FURY);
                    _events.Repeat(30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 64068 - Mogu'shan Engine Keeper
struct npc_msv_mogu_engine_keeper : public ScriptedAI
{
    npc_msv_mogu_engine_keeper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ENHANCED_RECONSTRUCTION, 5s, 12s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ChoAction(me, 300.0f, ACTION_CONTINUE_ESCORT);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_ENHANCED_RECONSTRUCTION)
            {
                // Rebuilds a damaged ally (or itself); the heal over time comes from the triggered Reconstructing
                Unit* target = DoSelectLowestHpFriendly(40.0f, 1);
                DoCast(target ? target : me, SPELL_ENHANCED_RECONSTRUCTION);
                _events.Repeat(30s);
            }
        }
    }

private:
    EventMap _events;
};

void AddSC_mogu_shan_vault()
{
    RegisterMogushanVaultCreatureAI(npc_msv_cursed_mogu_sculpture);
    RegisterSpellScript(spell_msv_ghost_essence);
    RegisterSpellScript(spell_msv_petrification);
    RegisterMogushanVaultCreatureAI(npc_msv_enormous_stone_quilen);
    RegisterMogushanVaultCreatureAI(npc_msv_stone_quilen);
    RegisterMogushanVaultCreatureAI(npc_msv_zandalari_skullcharger);
    RegisterMogushanVaultCreatureAI(npc_msv_spirit_kings_intro);
    RegisterMogushanVaultCreatureAI(npc_msv_lorewalker_cho);
    RegisterMogushanVaultCreatureAI(npc_msv_mogu_secret_keeper);
    RegisterMogushanVaultCreatureAI(npc_msv_mogu_warden);
    RegisterMogushanVaultCreatureAI(npc_msv_mogu_engine_keeper);
}
