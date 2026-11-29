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
#include "dragon_soul.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum YorsahjTexts
{
    // Shath'Yar yells, each with a whispered translation
    SAY_AGGRO           = 0,
    SAY_DEATH           = 1,
    SAY_INTRO           = 2,
    SAY_KILL            = 3,
    SAY_SPELL           = 4,
    WHISPER_AGGRO       = 5,
    WHISPER_DEATH       = 6,
    WHISPER_INTRO       = 7,
    WHISPER_KILL        = 8,
    WHISPER_SPELL       = 9
};

enum YorsahjSpells
{
    SPELL_BERSERK                   = 26662,
    SPELL_VOID_BOLT                 = 104849,
    SPELL_VOID_BOLT_AOE             = 105416,
    SPELL_SEARING_BLOOD             = 105033,
    SPELL_DEEP_CORRUPTION           = 105171,
    SPELL_DEEP_CORRUPTION_AURA      = 103628,
    SPELL_DEEP_CORRUPTION_DMG       = 105173,
    SPELL_DIGESTIVE_ACID            = 105031,
    SPELL_DIGESTIVE_ACID_DUMMY      = 105562,
    SPELL_DIGESTIVE_ACID_DMG        = 105573,
    SPELL_MANA_VOID_SUMMON          = 105034,
    SPELL_MANA_VOID                 = 105530,
    SPELL_MANA_DIFFUSION            = 108228,
    SPELL_CORRUPTED_MINIONS_AURA    = 105636,
    SPELL_PSYCHIC_SLICE             = 105671,

    SPELL_CRIMSON_BLOOD_OF_SHUMA    = 104897,
    SPELL_ACIDIC_BLOOD_OF_SHUMA     = 104898,
    SPELL_GLOWING_BLOOD_OF_SHUMA    = 104901,
    SPELL_BLACK_BLOOD_OF_SHUMA      = 104894,
    SPELL_SHADOWED_BLOOD_OF_SHUMA   = 104896,
    SPELL_COBALT_BLOOD_OF_SHUMA     = 105027,

    SPELL_FUSING_VAPORS             = 103968,
    SPELL_FUSING_VAPORS_IMMUNE      = 105904,

    SPELL_COLOR_COMBINATION_1       = 105420,   // Purple, Green, Blue (+ Black)
    SPELL_COLOR_COMBINATION_2       = 105435,   // Green, Red, Black (+ Blue)
    SPELL_COLOR_COMBINATION_3       = 105436,   // Green, Yellow, Red (+ Black)
    SPELL_COLOR_COMBINATION_4       = 105437,   // Blue, Purple, Yellow (+ Green)
    SPELL_COLOR_COMBINATION_5       = 105439,   // Blue, Black, Yellow (+ Purple)
    SPELL_COLOR_COMBINATION_6       = 105440,   // Purple, Red, Black (+ Yellow)

    SPELL_AURA_TALL_BLUE            = 105473,
    SPELL_AURA_TALL_RED             = 105474,
    SPELL_AURA_TALL_GREEN           = 105475,
    SPELL_AURA_TALL_YELLOW          = 105476,
    SPELL_AURA_TALL_PURPLE          = 105477,
    SPELL_AURA_TALL_BLACK           = 105478,

    SPELL_SPAWNING_POOL_1           = 105600,
    SPELL_SPAWNING_POOL_2           = 105601,
    SPELL_SPAWNING_POOL_3           = 105603
};

enum YorsahjEvents
{
    EVENT_BERSERK           = 1,
    EVENT_VOID_BOLT,
    EVENT_CALL_BLOOD_1,
    EVENT_CALL_BLOOD_2,
    EVENT_CALL_BLOOD_3,
    EVENT_CONTINUE,
    EVENT_SEARING_BLOOD,
    EVENT_DIGESTIVE_ACID,
    EVENT_CORRUPTED_MINIONS,
    EVENT_DEEP_CORRUPTION,
    EVENT_MANA_VOID_1,
    EVENT_MANA_VOID_2,
    EVENT_PSYCHIC_SLICE,
    EVENT_GLOBULE_MOVE
};

enum YorsahjCreatures
{
    NPC_MAW_OF_SHUMA        = 55544,
    NPC_ACIDIC_GLOBULE      = 55862,
    NPC_SHADOWED_GLOBULE    = 55863,
    NPC_GLOWING_GLOBULE     = 55864,
    NPC_CRIMSON_GLOBULE     = 55865,
    NPC_COBALT_GLOBULE      = 55866,
    NPC_DARK_GLOBULE        = 55867
};

enum YorsahjMisc
{
    ACTION_GLOBULE_ARRIVED  = 1,

    // Taste the Rainbow! combinations
    DATA_RAINBOW_BLACK_YELLOW   = 1,
    DATA_RAINBOW_RED_GREEN      = 2,
    DATA_RAINBOW_BLACK_BLUE     = 3,
    DATA_RAINBOW_PURPLE_YELLOW  = 4
};

Position const YorsahjGlobulePos[6] =
{
    { -1662.959961f, -2992.280029f, -173.52f, 3.63f }, // Crimson
    { -1723.760010f, -2935.330078f, -174.03f, 4.32f }, // Acidic
    { -1863.989990f, -2993.090088f, -174.12f, 5.86f }, // Glowing
    { -1808.229980f, -3136.739990f, -173.48f, 1.09f }, // Dark
    { -1663.890015f, -3077.129883f, -174.48f, 2.72f }, // Shadowed
    { -1722.599976f, -3137.159912f, -173.39f, 1.93f }  // Cobalt
};

Position const YorsahjMawPos = { -1762.56f, -3036.65f, -116.44f, 0.0f };
Position const YorsahjCenterPos = { -1765.66f, -3034.35f, -182.38f, 3.52f };

namespace
{
void TalkWithTranslation(Creature* me, uint8 yell, uint8 whisper)
{
    me->AI()->Talk(yell);
    for (MapReference const& ref : me->GetMap()->GetPlayers())
        if (Player* player = ref.GetSource())
            me->AI()->Talk(whisper, player);
}

bool IsGlobule(uint32 entry)
{
    switch (entry)
    {
        case NPC_CRIMSON_GLOBULE:
        case NPC_ACIDIC_GLOBULE:
        case NPC_GLOWING_GLOBULE:
        case NPC_DARK_GLOBULE:
        case NPC_SHADOWED_GLOBULE:
        case NPC_COBALT_GLOBULE:
            return true;
        default:
            return false;
    }
}
}

// 55312 - Yor'sahj the Unsleeping
struct boss_yorsahj_the_unsleeping : public BossAI
{
    boss_yorsahj_the_unsleeping(Creature* creature) : BossAI(creature, BOSS_YORSAHJ_THE_UNSLEEPING), _introDone(false), _combinationSpell(0),
        _bloodAbsorbed(false), _glowing(false), _secondMinionWave(false)
    {
        me->setActive(true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->GetTypeId() == TYPEID_PLAYER && me->IsWithinDistInMap(who, 70.0f))
        {
            _introDone = true;
            TalkWithTranslation(me, SAY_INTRO, WHISPER_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void Reset() override
    {
        _Reset();
        _bloodAbsorbed = false;
        _glowing = false;
        _secondMinionWave = false;
        _combinationSpell = 0;
        _rainbow.clear();
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        if (instance->GetBossState(BOSS_MORCHOK) != DONE)
        {
            EnterEvadeMode();
            DSTeleportAllPlayers(me->GetMap(), DSTeleportPos[0]);
            return;
        }

        _JustEngagedWith(who);
        TalkWithTranslation(me, SAY_AGGRO, WHISPER_AGGRO);
        events.ScheduleEvent(EVENT_BERSERK, 10min);
        events.ScheduleEvent(EVENT_VOID_BOLT, 6s);
        events.ScheduleEvent(EVENT_CALL_BLOOD_1, 22s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        TalkWithTranslation(me, SAY_DEATH, WHISPER_DEATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            TalkWithTranslation(me, SAY_KILL, WHISPER_KILL);
    }

    uint32 GetData(uint32 type) const override
    {
        return std::find(_rainbow.begin(), _rainbow.end(), type) != _rainbow.end() ? 1 : 0;
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_GLOBULE_ARRIVED && !_bloodAbsorbed)
        {
            _bloodAbsorbed = true;
            events.ScheduleEvent(EVENT_CONTINUE, 1s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->GetDistance(me->GetHomePosition()) > 150.0f)
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_VOID_BOLT:
                    if (_glowing)
                        DoCastAOE(SPELL_VOID_BOLT_AOE);
                    else
                        DoCastVictim(SPELL_VOID_BOLT);
                    events.Repeat(_glowing ? 5s : 9s);
                    break;
                case EVENT_CALL_BLOOD_1:
                    events.CancelEvent(EVENT_VOID_BOLT);
                    events.CancelEvent(EVENT_SEARING_BLOOD);
                    events.CancelEvent(EVENT_DIGESTIVE_ACID);
                    events.CancelEvent(EVENT_CORRUPTED_MINIONS);
                    events.CancelEvent(EVENT_DEEP_CORRUPTION);
                    events.CancelEvent(EVENT_MANA_VOID_1);
                    events.CancelEvent(EVENT_MANA_VOID_2);
                    for (uint32 spellId : { SPELL_CRIMSON_BLOOD_OF_SHUMA, SPELL_ACIDIC_BLOOD_OF_SHUMA, SPELL_GLOWING_BLOOD_OF_SHUMA,
                        SPELL_BLACK_BLOOD_OF_SHUMA, SPELL_SHADOWED_BLOOD_OF_SHUMA, SPELL_COBALT_BLOOD_OF_SHUMA, SPELL_SPAWNING_POOL_1,
                        SPELL_SPAWNING_POOL_2, SPELL_SPAWNING_POOL_3 })
                        me->RemoveAurasDueToSpell(spellId);
                    summons.DespawnEntry(NPC_MAW_OF_SHUMA);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    _bloodAbsorbed = false;
                    _glowing = false;
                    me->NearTeleportTo(YorsahjCenterPos);
                    events.ScheduleEvent(EVENT_CALL_BLOOD_2, 1s);
                    break;
                case EVENT_CALL_BLOOD_2:
                {
                    TalkWithTranslation(me, SAY_SPELL, WHISPER_SPELL);
                    std::vector<uint32> globules = SelectRandomGlobules();
                    for (uint32 entry : globules)
                        if (Creature* globule = me->SummonCreature(entry, YorsahjGlobulePos[GetGlobulePosIndex(entry)], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s))
                            globule->SetUninteractible(true);
                    events.ScheduleEvent(EVENT_CALL_BLOOD_3, 1s);
                    break;
                }
                case EVENT_CALL_BLOOD_3:
                    DoCastSelf(_combinationSpell);
                    break;
                case EVENT_CONTINUE:
                    AbsorbGlobules();
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    events.ScheduleEvent(EVENT_VOID_BOLT, 6s, 7s);
                    events.ScheduleEvent(EVENT_CALL_BLOOD_1, 62s);
                    break;
                case EVENT_SEARING_BLOOD:
                    DoCastAOE(SPELL_SEARING_BLOOD, CastSpellExtraArgs(SPELLVALUE_MAX_TARGETS, me->GetMap()->Is25ManRaid() ? 8 : 3));
                    events.Repeat(_glowing ? 3500ms : 6s);
                    break;
                case EVENT_DIGESTIVE_ACID:
                    DoCastSelf(SPELL_DIGESTIVE_ACID);
                    events.Repeat(_glowing ? 3500ms : 8300ms);
                    break;
                case EVENT_CORRUPTED_MINIONS:
                    DoCastSelf(SPELL_SPAWNING_POOL_1, true);
                    DoCastSelf(SPELL_SPAWNING_POOL_2, true);
                    DoCastSelf(SPELL_SPAWNING_POOL_3, true);
                    DoCastSelf(SPELL_CORRUPTED_MINIONS_AURA);
                    // Glowing Blood doubles the waves
                    if (_glowing && !_secondMinionWave)
                    {
                        _secondMinionWave = true;
                        events.Repeat(30s);
                    }
                    break;
                case EVENT_DEEP_CORRUPTION:
                    DoCastAOE(SPELL_DEEP_CORRUPTION);
                    events.Repeat(25s);
                    break;
                case EVENT_MANA_VOID_1:
                    DoCastAOE(SPELL_MANA_VOID);
                    events.ScheduleEvent(EVENT_MANA_VOID_2, 5s);
                    break;
                case EVENT_MANA_VOID_2:
                    DoCastSelf(SPELL_MANA_VOID_SUMMON);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    static uint8 GetGlobulePosIndex(uint32 entry)
    {
        switch (entry)
        {
            case NPC_CRIMSON_GLOBULE:   return 0;
            case NPC_ACIDIC_GLOBULE:    return 1;
            case NPC_GLOWING_GLOBULE:   return 2;
            case NPC_DARK_GLOBULE:      return 3;
            case NPC_SHADOWED_GLOBULE:  return 4;
            default:                    return 5;
        }
    }

    // Each surviving globule that reaches Yor'sahj gives him its Blood of Shu'ma
    void AbsorbGlobules()
    {
        std::list<Creature*> globules;
        me->GetCreatureListWithEntryInGrid(globules, 0, 150.0f);
        globules.remove_if([](Creature* creature) { return !IsGlobule(creature->GetEntry()) || !creature->IsAlive(); });

        for (Creature* globule : globules)
        {
            switch (globule->GetEntry())
            {
                case NPC_CRIMSON_GLOBULE:
                    DoCastSelf(SPELL_CRIMSON_BLOOD_OF_SHUMA, true);
                    events.ScheduleEvent(EVENT_SEARING_BLOOD, 5s, 7s);
                    break;
                case NPC_ACIDIC_GLOBULE:
                    me->SummonCreature(NPC_MAW_OF_SHUMA, YorsahjMawPos, TEMPSUMMON_TIMED_DESPAWN, 60s);
                    DoCastSelf(SPELL_ACIDIC_BLOOD_OF_SHUMA, true);
                    DoCastSelf(SPELL_DIGESTIVE_ACID_DUMMY, true);
                    events.ScheduleEvent(EVENT_DIGESTIVE_ACID, 7s, 9s);
                    break;
                case NPC_GLOWING_GLOBULE:
                    _glowing = true;
                    _secondMinionWave = false;
                    DoCastSelf(SPELL_GLOWING_BLOOD_OF_SHUMA, true);
                    break;
                case NPC_DARK_GLOBULE:
                    DoCastSelf(SPELL_BLACK_BLOOD_OF_SHUMA, true);
                    events.ScheduleEvent(EVENT_CORRUPTED_MINIONS, 1s);
                    break;
                case NPC_SHADOWED_GLOBULE:
                    DoCastSelf(SPELL_SHADOWED_BLOOD_OF_SHUMA, true);
                    events.ScheduleEvent(EVENT_DEEP_CORRUPTION, 3s, 4s);
                    break;
                case NPC_COBALT_GLOBULE:
                    DoCastSelf(SPELL_COBALT_BLOOD_OF_SHUMA, true);
                    events.ScheduleEvent(EVENT_MANA_VOID_1, 2s, 3s);
                    break;
                default:
                    break;
            }
            globule->DespawnOrUnsummon();
        }

        // Taste the Rainbow!
        if (me->HasAura(SPELL_BLACK_BLOOD_OF_SHUMA) && me->HasAura(SPELL_GLOWING_BLOOD_OF_SHUMA))
            _rainbow.push_back(DATA_RAINBOW_BLACK_YELLOW);
        if (me->HasAura(SPELL_CRIMSON_BLOOD_OF_SHUMA) && me->HasAura(SPELL_ACIDIC_BLOOD_OF_SHUMA))
            _rainbow.push_back(DATA_RAINBOW_RED_GREEN);
        if (me->HasAura(SPELL_BLACK_BLOOD_OF_SHUMA) && me->HasAura(SPELL_COBALT_BLOOD_OF_SHUMA))
            _rainbow.push_back(DATA_RAINBOW_BLACK_BLUE);
        if (me->HasAura(SPELL_SHADOWED_BLOOD_OF_SHUMA) && me->HasAura(SPELL_GLOWING_BLOOD_OF_SHUMA))
            _rainbow.push_back(DATA_RAINBOW_PURPLE_YELLOW);
    }

    std::vector<uint32> SelectRandomGlobules()
    {
        std::vector<uint32> globules;
        uint32 heroicExtra = 0;
        switch (urand(0, 5))
        {
            case 0:
                globules = { NPC_SHADOWED_GLOBULE, NPC_ACIDIC_GLOBULE, NPC_COBALT_GLOBULE };
                heroicExtra = NPC_DARK_GLOBULE;
                _combinationSpell = SPELL_COLOR_COMBINATION_1;
                break;
            case 1:
                globules = { NPC_ACIDIC_GLOBULE, NPC_CRIMSON_GLOBULE, NPC_DARK_GLOBULE };
                heroicExtra = NPC_COBALT_GLOBULE;
                _combinationSpell = SPELL_COLOR_COMBINATION_2;
                break;
            case 2:
                globules = { NPC_ACIDIC_GLOBULE, NPC_GLOWING_GLOBULE, NPC_CRIMSON_GLOBULE };
                heroicExtra = NPC_DARK_GLOBULE;
                _combinationSpell = SPELL_COLOR_COMBINATION_3;
                break;
            case 3:
                globules = { NPC_COBALT_GLOBULE, NPC_SHADOWED_GLOBULE, NPC_GLOWING_GLOBULE };
                heroicExtra = NPC_ACIDIC_GLOBULE;
                _combinationSpell = SPELL_COLOR_COMBINATION_4;
                break;
            case 4:
                globules = { NPC_COBALT_GLOBULE, NPC_DARK_GLOBULE, NPC_GLOWING_GLOBULE };
                heroicExtra = NPC_SHADOWED_GLOBULE;
                _combinationSpell = SPELL_COLOR_COMBINATION_5;
                break;
            default:
                globules = { NPC_SHADOWED_GLOBULE, NPC_CRIMSON_GLOBULE, NPC_DARK_GLOBULE };
                heroicExtra = NPC_GLOWING_GLOBULE;
                _combinationSpell = SPELL_COLOR_COMBINATION_6;
                break;
        }

        if (IsHeroic())
            globules.push_back(heroicExtra);
        return globules;
    }

    bool _introDone;
    uint32 _combinationSpell;
    bool _bloodAbsorbed;
    bool _glowing;
    bool _secondMinionWave;
    std::vector<uint32> _rainbow;
};

// 55862, 55863, 55864, 55865, 55866, 55867 - Globules
struct npc_yorsahj_the_unsleeping_globule : public ScriptedAI
{
    npc_yorsahj_the_unsleeping_globule(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _arrived(false)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_CRIMSON_GLOBULE:   DoCastSelf(SPELL_AURA_TALL_RED, true); break;
            case NPC_ACIDIC_GLOBULE:    DoCastSelf(SPELL_AURA_TALL_GREEN, true); break;
            case NPC_GLOWING_GLOBULE:   DoCastSelf(SPELL_AURA_TALL_YELLOW, true); break;
            case NPC_DARK_GLOBULE:      DoCastSelf(SPELL_AURA_TALL_BLACK, true); break;
            case NPC_SHADOWED_GLOBULE:  DoCastSelf(SPELL_AURA_TALL_PURPLE, true); break;
            case NPC_COBALT_GLOBULE:    DoCastSelf(SPELL_AURA_TALL_BLUE, true); break;
            default: break;
        }
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        switch (spellInfo->Id)
        {
            case SPELL_COLOR_COMBINATION_1:
            case SPELL_COLOR_COMBINATION_2:
            case SPELL_COLOR_COMBINATION_3:
            case SPELL_COLOR_COMBINATION_4:
            case SPELL_COLOR_COMBINATION_5:
            case SPELL_COLOR_COMBINATION_6:
                _events.ScheduleEvent(EVENT_GLOBULE_MOVE, 2s);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_FUSING_VAPORS_IMMUNE, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_GLOBULE_MOVE)
        {
            // the globule slowly crawls towards Yor'sahj
            me->SetSpeedRate(MOVE_RUN, 0.47142876f);
            me->SetUninteractible(false);
            DoCastSelf(SPELL_FUSING_VAPORS, true);
            if (Creature* yorsahj = _instance ? _instance->GetCreature(BOSS_YORSAHJ_THE_UNSLEEPING) : nullptr)
                me->GetMotionMaster()->MoveFollow(yorsahj, 0.0f, 0.0f);
        }

        if (_arrived || !me->isMoving())
            return;

        if (Creature* yorsahj = _instance ? _instance->GetCreature(BOSS_YORSAHJ_THE_UNSLEEPING) : nullptr)
        {
            if (me->IsWithinDist2d(yorsahj, yorsahj->GetCombatReach() + 1.0f))
            {
                _arrived = true;
                me->StopMoving();
                yorsahj->AI()->DoAction(ACTION_GLOBULE_ARRIVED);
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _arrived;
};

// 56265 - Forgotten One
struct npc_yorsahj_the_unsleeping_forgotten_one : public ScriptedAI
{
    npc_yorsahj_the_unsleeping_forgotten_one(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_CONTINUE, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CONTINUE:
                    // fixates a random player
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    {
                        AddThreat(target, 1000000.0f);
                        AttackStart(target);
                    }
                    _events.ScheduleEvent(EVENT_PSYCHIC_SLICE, 6s, 20s);
                    break;
                case EVENT_PSYCHIC_SLICE:
                    DoCastVictim(SPELL_PSYCHIC_SLICE);
                    _events.Repeat(15s, 20s);
                    break;
                default:
                    break;
            }
        }

        UpdateVictim();
    }

private:
    EventMap _events;
};

// 56231 - Mana Void
struct npc_yorsahj_the_unsleeping_mana_void : public ScriptedAI
{
    npc_yorsahj_the_unsleeping_mana_void(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_MANA_DIFFUSION, true);
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 103628 - Deep Corruption
class spell_yorsahj_the_unsleeping_deep_corruption : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        // at five stacks the corruption bursts
        if (GetStackAmount() >= 5)
        {
            GetTarget()->CastSpell(GetTarget(), SPELL_DEEP_CORRUPTION_DMG, true);
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_yorsahj_the_unsleeping_deep_corruption::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 105171 - Deep Corruption
class spell_yorsahj_the_unsleeping_deep_corruption_aoe : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DEEP_CORRUPTION_AURA);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_yorsahj_the_unsleeping_deep_corruption_aoe::OnRemove, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 105571 - Digestive Acid
class spell_yorsahj_the_unsleeping_digestive_acid_aoe : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // never the tank, 4 players (8 in 25 player raids)
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* yorsahj = instance->GetCreature(BOSS_YORSAHJ_THE_UNSLEEPING))
                if (Unit* tank = yorsahj->GetVictim())
                    targets.remove(tank);

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 8 : 4);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DIGESTIVE_ACID_DMG, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yorsahj_the_unsleeping_digestive_acid_aoe::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_yorsahj_the_unsleeping_digestive_acid_aoe::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 105530 - Mana Void
class spell_yorsahj_the_unsleeping_mana_void : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // only mana users are drained
        targets.remove_if([](WorldObject* object)
        {
            Player* player = object->ToPlayer();
            return !player || player->GetPowerType() != POWER_MANA;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yorsahj_the_unsleeping_mana_void::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yorsahj_the_unsleeping_mana_void::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Taste the Rainbow!
class achievement_taste_the_rainbow : public AchievementCriteriaScript
{
public:
    achievement_taste_the_rainbow(char const* scriptName, uint32 combination) : AchievementCriteriaScript(scriptName), _combination(combination) { }

    bool OnCheck(Player* /*source*/, Unit* target) override
    {
        if (!target || !target->IsAIEnabled())
            return false;

        return target->GetAI()->GetData(_combination) != 0;
    }

private:
    uint32 _combination;
};

void AddSC_boss_yorsahj_the_unsleeping()
{
    RegisterDragonSoulCreatureAI(boss_yorsahj_the_unsleeping);
    RegisterDragonSoulCreatureAI(npc_yorsahj_the_unsleeping_globule);
    RegisterDragonSoulCreatureAI(npc_yorsahj_the_unsleeping_forgotten_one);
    RegisterDragonSoulCreatureAI(npc_yorsahj_the_unsleeping_mana_void);
    RegisterSpellScript(spell_yorsahj_the_unsleeping_deep_corruption);
    RegisterSpellScript(spell_yorsahj_the_unsleeping_deep_corruption_aoe);
    RegisterSpellScript(spell_yorsahj_the_unsleeping_digestive_acid_aoe);
    RegisterSpellScript(spell_yorsahj_the_unsleeping_mana_void);
    new achievement_taste_the_rainbow("achievement_taste_the_rainbow_BY", DATA_RAINBOW_BLACK_YELLOW);
    new achievement_taste_the_rainbow("achievement_taste_the_rainbow_RG", DATA_RAINBOW_RED_GREEN);
    new achievement_taste_the_rainbow("achievement_taste_the_rainbow_BB", DATA_RAINBOW_BLACK_BLUE);
    new achievement_taste_the_rainbow("achievement_taste_the_rainbow_PY", DATA_RAINBOW_PURPLE_YELLOW);
}
