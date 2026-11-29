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
#include "temple_of_jade_serpent.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

enum LorewalkerSpells
{
    SPELL_ROOT_SELF             = 106822,
    SPELL_MEDITATION            = 122715,

    // Sun
    SPELL_SUN                   = 107349,
    SPELL_GROW_LOW              = 104921,
    SPELL_SUNFIRE_RAYS          = 107223,

    // Zao Sunseeker
    SPELL_SHOOT_SUN             = 112084,
    SPELL_HELLFIRE_ARROWS       = 113017,
    SPELL_SHA_CORRUPTION_ZAO    = 120000,

    // Haunting Sha
    SPELL_HAUNTING_GAZE         = 114646,

    // Strife and Peril
    SPELL_AGONY                 = 114571,
    SPELL_DISSIPATION           = 113379,
    SPELL_INTENSITY             = 113315,
    SPELL_ULTIMATE_POWER        = 113309,

    // Trash of the sanctum
    SPELL_CLAW                  = 31289,
    SPELL_SERRATED_SLASH        = 128051,
    SPELL_SHROUD_OF_GOLD        = 88023,
    SPELL_SLOW                  = 31589,
    SPELL_AERIALISTS_KICK       = 114805,
    SPELL_THROW_TORCH           = 114803,
    SPELL_SONGBIRD_SERENADE     = 114826,
    SPELL_BUBBLE_SPRAY          = 114811
};

enum LorewalkerTexts
{
    SAY_INTRO_0                 = 0,
    SAY_INTRO_1                 = 1,
    SAY_INTRO_2                 = 2,
    SAY_INTRO_3                 = 3,
    SAY_SUNS_0                  = 4,
    SAY_SUNS_1                  = 5,
    SAY_SUNS_2                  = 6,
    SAY_SUNS_3                  = 7,
    SAY_SUNS_4                  = 8,
    SAY_AFTER_ZAO               = 9,
    SAY_TRIAL_0                 = 10,
    SAY_TRIAL_1                 = 11,
    SAY_TRIAL_2                 = 12,
    SAY_TRIAL_3                 = 13,
    SAY_TRIAL_4                 = 14,

    // Zao Sunseeker
    SAY_ZAO_INTRO               = 0,

    // The Talking Fish: one of four lines
    SAY_FISH_AGGRO              = 0,
    SAY_FISH_AGGRO_COUNT        = 4
};

enum LorewalkerEvents
{
    EVENT_INTRO_1               = 1,
    EVENT_INTRO_2,
    EVENT_INTRO_3,
    EVENT_SUNS_1,
    EVENT_SUNS_2,
    EVENT_SUNS_3,
    EVENT_SUNS_4,
    EVENT_TRIAL_1,
    EVENT_TRIAL_2,
    EVENT_TRIAL_3,
    EVENT_TRIAL_4,

    // Sun
    EVENT_SUNFIRE_RAYS,

    // Zao Sunseeker
    EVENT_ZAO_SHOOT_SUN,
    EVENT_ZAO_INTRO_DONE,
    EVENT_ZAO_HELLFIRE_ARROWS,

    // Haunting Sha
    EVENT_HAUNTING_GAZE,

    // Strife and Peril
    EVENT_AGONY,
    EVENT_INTENSITY_TICK,

    // Trash
    EVENT_SPELL_1,
    EVENT_SPELL_2,
    EVENT_SPELL_3
};

enum LorewalkerMisc
{
    POINT_LOREWALKER_1          = 1,
    POINT_HAUNTING_SHA_ZAO      = 2,
    INTENSITY_MAX_STACKS        = 10
};

Position const LorewalkerMovePos1   = { 838.033f, -2480.518f, 176.744f };
Position const LorewalkerMovePos2   = { 834.643f, -2490.361f, 179.897f };
float const LorewalkerFacing        = 1.239f;

// 56843 - Lorewalker Stonestep
struct boss_lorewalker_stonestep : public ScriptedAI
{
    boss_lorewalker_stonestep(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _introDone(false) { }

    void Reset() override
    {
        _events.Reset();
        if (_instance->GetBossState(BOSS_LOREWALKER_STONESTEP) != DONE)
            DoCastSelf(SPELL_ROOT_SELF, true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_introDone || who->GetTypeId() != TYPEID_PLAYER || !me->IsWithinDist(who, 40.0f))
            return;

        _introDone = true;
        if (_instance->GetBossState(BOSS_LOREWALKER_STONESTEP) != NOT_STARTED)
            return;

        // The scroll stays dead across a restart while the encounter itself is not saved as started
        if (!me->FindNearestCreature(NPC_CORRUPTED_SCROLL, 40.0f))
            me->GetMap()->SummonCreature(NPC_CORRUPTED_SCROLL, CorruptedScrollPos);

        Talk(SAY_INTRO_0);
        _events.ScheduleEvent(EVENT_INTRO_1, 8s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_LOREWALKER_SUNS:
                _events.Reset();
                me->RemoveAurasDueToSpell(SPELL_ROOT_SELF);
                Talk(SAY_SUNS_0);
                _events.ScheduleEvent(EVENT_SUNS_1, 9600ms);
                break;
            case ACTION_LOREWALKER_TRIAL:
                _events.Reset();
                me->RemoveAurasDueToSpell(SPELL_ROOT_SELF);
                Talk(SAY_TRIAL_0);
                _events.ScheduleEvent(EVENT_TRIAL_1, 9600ms);
                break;
            case ACTION_LOREWALKER_TALK_AFTER_ZAO:
                Talk(SAY_AFTER_ZAO);
                break;
            case ACTION_LOREWALKER_RESET:
                _events.Reset();
                me->RemoveAurasDueToSpell(SPELL_MEDITATION);
                me->GetMotionMaster()->MoveTargetedHome();
                DoCastSelf(SPELL_ROOT_SELF, true);
                _introDone = false;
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
                case EVENT_INTRO_1:
                    Talk(SAY_INTRO_1);
                    _events.ScheduleEvent(EVENT_INTRO_2, 16s);
                    break;
                case EVENT_INTRO_2:
                    Talk(SAY_INTRO_2);
                    _events.ScheduleEvent(EVENT_INTRO_3, 9500ms);
                    break;
                case EVENT_INTRO_3:
                    Talk(SAY_INTRO_3);
                    break;
                case EVENT_SUNS_1:
                    Talk(SAY_SUNS_1);
                    me->GetMotionMaster()->MovePoint(POINT_LOREWALKER_1, LorewalkerMovePos1);
                    _events.ScheduleEvent(EVENT_SUNS_2, 800ms);
                    break;
                case EVENT_SUNS_2:
                    Talk(SAY_SUNS_2);
                    me->GetMotionMaster()->MovePoint(POINT_LOREWALKER_1, LorewalkerMovePos2);
                    _events.ScheduleEvent(EVENT_SUNS_3, 2800ms);
                    break;
                case EVENT_SUNS_3:
                {
                    Talk(SAY_SUNS_3);
                    me->SetFacingTo(LorewalkerFacing);
                    std::list<Creature*> suns;
                    me->GetCreatureListWithEntryInGrid(suns, NPC_SUN, 80.0f);
                    for (Creature* sun : suns)
                        if (sun->IsAIEnabled())
                            sun->AI()->DoAction(ACTION_SUN_ACTIVATE);
                    _events.ScheduleEvent(EVENT_SUNS_4, 4200ms);
                    break;
                }
                case EVENT_SUNS_4:
                    DoCastSelf(SPELL_MEDITATION);
                    Talk(SAY_SUNS_4);
                    break;
                case EVENT_TRIAL_1:
                    Talk(SAY_TRIAL_1);
                    me->GetMotionMaster()->MovePoint(POINT_LOREWALKER_1, LorewalkerMovePos1);
                    _events.ScheduleEvent(EVENT_TRIAL_2, 8s);
                    break;
                case EVENT_TRIAL_2:
                    Talk(SAY_TRIAL_2);
                    me->GetMotionMaster()->MovePoint(POINT_LOREWALKER_1, LorewalkerMovePos2);
                    _events.ScheduleEvent(EVENT_TRIAL_3, 5100ms);
                    break;
                case EVENT_TRIAL_3:
                    Talk(SAY_TRIAL_3);
                    me->SetFacingTo(LorewalkerFacing);
                    _events.ScheduleEvent(EVENT_TRIAL_4, 6s);
                    break;
                case EVENT_TRIAL_4:
                    DoCastSelf(SPELL_MEDITATION);
                    Talk(SAY_TRIAL_4);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _introDone;
};

// 56915 - Sun
struct npc_lorewalker_sun : public ScriptedAI
{
    npc_lorewalker_sun(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        // Hidden until the Lorewalker has told their story; an evade must not hide them again
        me->SetCanMelee(false);
        me->SetDisableGravity(true);
        me->SetUninteractible(true);
        me->SetFacingTo(LorewalkerFacing);
        DoCastSelf(SPELL_SUN, true);
        DoCastSelf(SPELL_GROW_LOW, true);
    }

    void Reset() override { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SUN_ACTIVATE)
            return;

        me->SetUninteractible(false);
        _events.ScheduleEvent(EVENT_SUNFIRE_RAYS, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        // The suns burn whoever is close from the moment they wake up, combat or not
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SUNFIRE_RAYS)
        {
            DoCastAOE(SPELL_SUNFIRE_RAYS, true);
            _events.Repeat(5s);
        }
    }

private:
    EventMap _events;
};

// 58826 - Zao Sunseeker
struct npc_zao_sunseeker : public ScriptedAI
{
    npc_zao_sunseeker(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _corrupted(false), _started(false)
    {
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        me->SetCanMelee(false);
        _events.ScheduleEvent(EVENT_ZAO_SHOOT_SUN, 15s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ZAO_START:
                if (_started)
                    break;
                _started = true;
                _events.CancelEvent(EVENT_ZAO_SHOOT_SUN);
                Talk(SAY_ZAO_INTRO);
                _events.ScheduleEvent(EVENT_ZAO_INTRO_DONE, 32600ms);
                break;
            case ACTION_ZAO_CORRUPT:
                Corrupt();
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
                case EVENT_ZAO_SHOOT_SUN:
                {
                    std::list<Creature*> suns;
                    me->GetCreatureListWithEntryInGrid(suns, NPC_SUN, 50.0f);
                    if (!suns.empty())
                    {
                        DoCast(Trinity::Containers::SelectRandomContainerElement(suns), SPELL_SHOOT_SUN, true);
                        _events.Repeat(3s);
                    }
                    break;
                }
                case EVENT_ZAO_INTRO_DONE:
                    if (Creature* lorewalker = _instance->GetCreature(BOSS_LOREWALKER_STONESTEP))
                        if (lorewalker->IsAIEnabled())
                            lorewalker->AI()->DoAction(ACTION_LOREWALKER_TALK_AFTER_ZAO);
                    // No haunting sha reached him (they were all killed): the sha corrupts him anyway
                    Corrupt();
                    _events.ScheduleEvent(EVENT_ZAO_HELLFIRE_ARROWS, 1s);
                    break;
                case EVENT_ZAO_HELLFIRE_ARROWS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_HELLFIRE_ARROWS, true);
                    _events.Repeat(3s);
                    break;
                default:
                    break;
            }
        }

        if (_corrupted)
            UpdateVictim();
    }

private:
    void Corrupt()
    {
        if (_corrupted)
            return;

        _corrupted = true;
        me->SetFaction(FACTION_MONSTER);
        me->SetUninteractible(false);
        me->SetImmuneToPC(false);
        DoCastSelf(SPELL_SHA_CORRUPTION_ZAO, true);
        DoZoneInCombat();
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _corrupted;
    bool _started;
};

// 58856 - Haunting Sha
struct npc_haunting_sha : public ScriptedAI
{
    npc_haunting_sha(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _toZao(false) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER);
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_HAUNTING_GAZE, 1s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_HAUNTING_SHA_TO_ZAO || _toZao)
            return;

        Creature* zao = _instance->GetCreature(DATA_ZAO_SUNSEEKER);
        if (!zao)
            return;

        _toZao = true;
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->CombatStop(true);
        me->SetUninteractible(true);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_HAUNTING_SHA_ZAO, zao->GetPosition());
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_HAUNTING_SHA_ZAO)
            return;

        if (Creature* zao = _instance->GetCreature(DATA_ZAO_SUNSEEKER))
            if (zao->IsAIEnabled())
                zao->AI()->DoAction(ACTION_ZAO_CORRUPT);

        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_toZao || !UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_HAUNTING_GAZE)
        {
            DoCastVictim(SPELL_HAUNTING_GAZE);
            _events.Repeat(2s);
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _toZao;
};

// 59051 - Strife, 59726 - Peril
// While they keep being hit they gain Intensity (Ultimate Power at ten stacks), when left alone they lose it to Dissipation.
struct npc_lorewalker_strife_peril : public ScriptedAI
{
    npc_lorewalker_strife_peril(Creature* creature) : ScriptedAI(creature), _intensity(0), _hitSinceLastTick(false) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER);
        DoZoneInCombat();
    }

    void Reset() override
    {
        _events.Reset();
        _intensity = 0;
        _hitSinceLastTick = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_AGONY, 1s);
        _events.ScheduleEvent(EVENT_INTENSITY_TICK, 2s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage)
            _hitSinceLastTick = true;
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
                case EVENT_AGONY:
                    DoCastVictim(SPELL_AGONY);
                    _events.Repeat(2s);
                    break;
                case EVENT_INTENSITY_TICK:
                    if (_hitSinceLastTick)
                    {
                        if (me->HasAura(SPELL_DISSIPATION))
                            me->RemoveAuraFromStack(SPELL_DISSIPATION);
                        else
                            DoCastSelf(SPELL_INTENSITY, true);

                        if (++_intensity >= INTENSITY_MAX_STACKS)
                        {
                            _intensity = 0;
                            me->RemoveAurasDueToSpell(SPELL_INTENSITY);
                            DoCastSelf(SPELL_ULTIMATE_POWER);
                        }
                    }
                    else
                    {
                        if (me->HasAura(SPELL_INTENSITY))
                            me->RemoveAuraFromStack(SPELL_INTENSITY);
                        else
                            DoCastSelf(SPELL_DISSIPATION, true);

                        _intensity = std::max(_intensity - 1, -int32(INTENSITY_MAX_STACKS));
                    }
                    _hitSinceLastTick = false;
                    _events.Repeat(2s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    int32 _intensity;
    bool _hitSinceLastTick;
};

// Simple casters among the corrupted figures of the sanctum
struct npc_tjs_sanctum_trash : public ScriptedAI
{
    npc_tjs_sanctum_trash(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

    virtual void ExecuteEvent(uint32 /*eventId*/) { }

protected:
    EventMap _events;
};

// 59544 - The Nodding Tiger
struct npc_nodding_tiger : public npc_tjs_sanctum_trash
{
    npc_nodding_tiger(Creature* creature) : npc_tjs_sanctum_trash(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_SPELL_1)
        {
            DoCastVictim(SPELL_CLAW);
            _events.Repeat(3s);
        }
    }
};

// 59545 - The Golden Beetle
struct npc_golden_beetle : public npc_tjs_sanctum_trash
{
    npc_golden_beetle(Creature* creature) : npc_tjs_sanctum_trash(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
        _events.ScheduleEvent(EVENT_SPELL_2, 4s);
        _events.ScheduleEvent(EVENT_SPELL_3, 6s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SPELL_1:
                DoCastVictim(SPELL_SERRATED_SLASH);
                _events.Repeat(10s);
                break;
            case EVENT_SPELL_2:
                DoCastSelf(SPELL_SHROUD_OF_GOLD);
                _events.Repeat(5s);
                break;
            case EVENT_SPELL_3:
                DoCastVictim(SPELL_SLOW);
                _events.Repeat(15s);
                break;
            default:
                break;
        }
    }
};

// 59547 - Jiang, 65317 - Xiang
struct npc_jiang_xiang : public npc_tjs_sanctum_trash
{
    npc_jiang_xiang(Creature* creature) : npc_tjs_sanctum_trash(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
        _events.ScheduleEvent(EVENT_SPELL_2, 4s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SPELL_1:
                DoCastVictim(SPELL_AERIALISTS_KICK);
                _events.Repeat(10s);
                break;
            case EVENT_SPELL_2:
                DoCastVictim(SPELL_THROW_TORCH);
                _events.Repeat(5s);
                break;
            default:
                break;
        }
    }
};

// 59553 - The Songbird Queen
struct npc_songbird_queen : public npc_tjs_sanctum_trash
{
    npc_songbird_queen(Creature* creature) : npc_tjs_sanctum_trash(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_SPELL_1)
        {
            DoCastVictim(SPELL_SONGBIRD_SERENADE);
            _events.Repeat(10s);
        }
    }
};

// 59546 - The Talking Fish
struct npc_talking_fish : public npc_tjs_sanctum_trash
{
    npc_talking_fish(Creature* creature) : npc_tjs_sanctum_trash(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(SAY_FISH_AGGRO + urand(0, SAY_FISH_AGGRO_COUNT - 1));
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_SPELL_1)
        {
            DoCastVictim(SPELL_BUBBLE_SPRAY);
            _events.Repeat(10s);
        }
    }
};

void AddSC_boss_lorewalker_stonestep()
{
    RegisterTempleOfJadeSerpentCreatureAI(boss_lorewalker_stonestep);
    RegisterTempleOfJadeSerpentCreatureAI(npc_lorewalker_sun);
    RegisterTempleOfJadeSerpentCreatureAI(npc_zao_sunseeker);
    RegisterTempleOfJadeSerpentCreatureAI(npc_haunting_sha);
    RegisterTempleOfJadeSerpentCreatureAI(npc_lorewalker_strife_peril);
    RegisterTempleOfJadeSerpentCreatureAI(npc_nodding_tiger);
    RegisterTempleOfJadeSerpentCreatureAI(npc_golden_beetle);
    RegisterTempleOfJadeSerpentCreatureAI(npc_jiang_xiang);
    RegisterTempleOfJadeSerpentCreatureAI(npc_songbird_queen);
    RegisterTempleOfJadeSerpentCreatureAI(npc_talking_fish);
}
