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
#include "stormstout_brewery.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <cmath>
#include <iterator>

enum YanZhuSpells
{
    // Yan-Zhu the Uncasked
    SPELL_BREW_BOLT                 = 114548,
    SPELL_BLOAT                     = 106546,
    SPELL_BLACKOUT_BREW_DEBUFF      = 106851,
    SPELL_BLACKOUT_DRUNK            = 106857,
    SPELL_CARBONATION               = 115003,
    SPELL_BUBBLE_SHIELD             = 106563,

    // Uncle Gao: the brews come to life
    SPELL_COSMETIC_SMALL_SPAWN      = 128242,
    SPELL_COSMETIC_MEDIUM_SPAWN     = 128243,
    SPELL_COSMETIC_LARGE_SPAWN      = 128244,

    // Fizzy Bubble
    SPELL_FIZZY_BUBBLE_VISUAL       = 114458
};

enum YanZhuTexts
{
    // Uncle Gao
    SAY_GAO_SUMMON_1                = 0,
    SAY_GAO_SUMMON_2                = 1,
    SAY_GAO_SUMMON_3                = 2,
    SAY_GAO_SUMMON_BOSS             = 3,
    SAY_GAO_BOSS_DEATH              = 4
};

enum YanZhuEvents
{
    // Uncle Gao
    EVENT_GAO_CRAFT                 = 1,
    EVENT_GAO_SUMMON,

    // Yan-Zhu the Uncasked
    EVENT_BREW_BOLT,
    EVENT_BLOAT,
    EVENT_BLACKOUT_BREW,
    EVENT_CARBONATION,
    EVENT_YEASTY_ADDS,
    EVENT_BUBBLE_SHIELD
};

enum YanZhuActions
{
    ACTION_YAN_ZHU_DEFEATED         = 1
};

enum GaoStages
{
    GAO_STAGE_IDLE                  = 0,
    GAO_STAGE_MEDIUM_ADDS,
    GAO_STAGE_SMALL_ADDS,
    GAO_STAGE_LARGE_ADDS,
    GAO_STAGE_BOSS,
    GAO_STAGE_DONE
};

enum YanZhuMisc
{
    BUBBLE_SHIELD_COUNT             = 8,
    YEASTY_ADD_COUNT                = 8,
    FIZZY_BUBBLE_COUNT              = 6
};

Position const YanZhuSpawnPos = { -703.44f, 1162.43f, 166.22f, 0.24f };

Position const SmallBrewPos[] =
{
    { -709.23f, 1152.57f, 166.22f, 0.17f },
    { -711.52f, 1160.55f, 166.22f, 0.17f },
    { -713.58f, 1168.67f, 166.22f, 0.17f },
    { -701.03f, 1154.85f, 166.22f, 0.17f },
    { -703.38f, 1162.76f, 166.22f, 0.17f },
    { -705.75f, 1170.97f, 166.22f, 0.17f },
    { -693.20f, 1157.04f, 166.22f, 0.17f },
    { -695.33f, 1165.07f, 166.22f, 0.17f },
    { -697.44f, 1173.05f, 166.22f, 0.17f }
};

Position const MediumBrewPos[] =
{
    { -700.52f, 1167.84f, 166.22f, 0.25f },
    { -698.25f, 1159.97f, 166.22f, 0.25f },
    { -708.61f, 1165.69f, 166.22f, 0.25f },
    { -706.43f, 1157.70f, 166.22f, 0.25f }
};

Position const LargeBrewPos[] =
{
    { -702.09f, 1158.76f, 166.22f, 0.24f },
    { -704.20f, 1166.94f, 166.22f, 0.24f }
};

// 59074 - Uncle Gao
struct npc_sb_uncle_gao : public ScriptedAI
{
    npc_sb_uncle_gao(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _stage(GAO_STAGE_IDLE),
        _stageSummoned(false) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        if (_instance->GetBossState(BOSS_YAN_ZHU) == DONE)
            _stage = GAO_STAGE_DONE;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // Players coming up the stairs into the brewing room
        if (_stage != GAO_STAGE_IDLE || who->GetTypeId() != TYPEID_PLAYER || who->ToPlayer()->IsGameMaster() || !who->IsAlive())
            return;

        if (me->IsWithinDist(who, 30.0f) && who->GetPositionZ() > 160.0f)
            StartBrewing();
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_YAN_ZHU_DEFEATED)
            return;

        _stage = GAO_STAGE_DONE;
        _events.Reset();
        Talk(SAY_GAO_BOSS_DEATH);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_YAN_ZHU)
        {
            summon->CastSpell(summon, SPELL_COSMETIC_LARGE_SPAWN, true);
            summon->CastSpell(summon, SPELL_COSMETIC_MEDIUM_SPAWN, true);
            summon->CastSpell(summon, SPELL_COSMETIC_SMALL_SPAWN, true);
        }
        else
            _adds.insert(summon->GetGUID());

        CreatureAI::DoZoneInCombat(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        OnAddGone(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        OnAddGone(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GAO_CRAFT:
                    me->HandleEmoteCommand(EMOTE_STATE_USE_STANDING);
                    break;
                case EVENT_GAO_SUMMON:
                    SummonStage();
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartBrewing()
    {
        // The brews of this instance are picked once and stay the same for every attempt
        _instance->SetData(DATA_BREW_LIGHT, 0);
        _instance->SetData(DATA_BREW_DARK, 0);
        AdvanceStage();
    }

    void AdvanceStage()
    {
        ++_stage;
        _stageSummoned = false;
        _adds.clear();

        switch (_stage)
        {
            case GAO_STAGE_MEDIUM_ADDS:
                Talk(SAY_GAO_SUMMON_1);
                _events.ScheduleEvent(EVENT_GAO_SUMMON, 9s);
                break;
            case GAO_STAGE_SMALL_ADDS:
                Talk(SAY_GAO_SUMMON_2);
                _events.ScheduleEvent(EVENT_GAO_SUMMON, 12s);
                break;
            case GAO_STAGE_LARGE_ADDS:
                Talk(SAY_GAO_SUMMON_3);
                _events.ScheduleEvent(EVENT_GAO_SUMMON, 9s);
                break;
            case GAO_STAGE_BOSS:
                _events.ScheduleEvent(EVENT_GAO_SUMMON, 5s);
                return;
            default:
                return;
        }

        _events.ScheduleEvent(EVENT_GAO_CRAFT, 2100ms);
    }

    // The alementals of each stage are made of the brews this instance rolled
    void SummonStage()
    {
        _stageSummoned = true;

        switch (_stage)
        {
            case GAO_STAGE_MEDIUM_ADDS:
                for (Position const& pos : MediumBrewPos)
                    if (Creature* add = me->SummonCreature(NPC_FIZZY_BREW_ALEMENTAL, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15s))
                        add->CastSpell(add, SPELL_COSMETIC_MEDIUM_SPAWN, true);
                break;
            case GAO_STAGE_SMALL_ADDS:
            {
                uint32 const entry = _instance->GetData(DATA_BREW_LIGHT) == BREW_CHOICE_SECOND ? NPC_BUBBLING_BREW_ALEMENTAL : NPC_YEASTY_BREW_ALEMENTAL;
                for (Position const& pos : SmallBrewPos)
                    if (Creature* add = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15s))
                        add->CastSpell(add, SPELL_COSMETIC_SMALL_SPAWN, true);
                break;
            }
            case GAO_STAGE_LARGE_ADDS:
            {
                uint32 const entry = _instance->GetData(DATA_BREW_DARK) == BREW_CHOICE_SECOND ? NPC_STOUT_BREW_ALEMENTAL : NPC_BLOATED_BREW_ALEMENTAL;
                for (Position const& pos : LargeBrewPos)
                    if (Creature* add = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15s))
                        add->CastSpell(add, SPELL_COSMETIC_LARGE_SPAWN, true);
                break;
            }
            case GAO_STAGE_BOSS:
                Talk(SAY_GAO_SUMMON_BOSS);
                me->SummonCreature(NPC_YAN_ZHU, YanZhuSpawnPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5min);
                return;
            default:
                return;
        }

        // Nothing could be summoned: do not stall the event
        if (_adds.empty())
            AdvanceStage();
    }

    void OnAddGone(Creature* summon)
    {
        if (_adds.erase(summon->GetGUID()) == 0)
            return;

        if (_stageSummoned && _adds.empty() && _stage < GAO_STAGE_BOSS)
            AdvanceStage();
    }

    InstanceScript* _instance;
    EventMap _events;
    GuidSet _adds;
    uint8 _stage;
    bool _stageSummoned;
};

// 59479 - Yan-Zhu the Uncasked
struct boss_yan_zhu : public BossAI
{
    boss_yan_zhu(Creature* creature) : BossAI(creature, BOSS_YAN_ZHU), _bubblingBrew(false), _blackoutBrew(false) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        SetCombatMovement(false);

        _bubblingBrew = instance->GetData(DATA_BREW_LIGHT) == BREW_CHOICE_SECOND;
        _blackoutBrew = instance->GetData(DATA_BREW_DARK) == BREW_CHOICE_SECOND;
        ApplyBrews();
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        ApplyBrews();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_BREW_BOLT, 2s);
        events.ScheduleEvent(EVENT_CARBONATION, 9s, 17s);

        if (_bubblingBrew)
            events.ScheduleEvent(EVENT_BUBBLE_SHIELD, 6s, 14s);
        else
            events.ScheduleEvent(EVENT_YEASTY_ADDS, 9s, 17s);

        if (_blackoutBrew)
            events.ScheduleEvent(EVENT_BLACKOUT_BREW, 8s);
        else
            events.ScheduleEvent(EVENT_BLOAT, 8s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (Creature* gao = instance->GetCreature(DATA_UNCLE_GAO))
            if (gao->IsAIEnabled())
                gao->AI()->DoAction(ACTION_YAN_ZHU_DEFEATED);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BREW_BOLT:
                // Yan-Zhu does not move: anyone out of melee range gets a Brew Bolt
                if (Unit* victim = me->GetVictim())
                    if (!me->IsWithinMeleeRange(victim))
                        DoCastVictim(SPELL_BREW_BOLT);
                events.Repeat(1s);
                break;
            case EVENT_BLOAT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                {
                    DoCast(target, SPELL_BLOAT);
                    events.Repeat(10s, 18s);
                }
                else
                    events.Repeat(1s);
                break;
            case EVENT_BLACKOUT_BREW:
                DoCastAOE(SPELL_BLACKOUT_BREW_DEBUFF);
                events.Repeat(8s);
                break;
            case EVENT_CARBONATION:
                // Only those floating on a Fizzy Bubble escape the Carbonation
                DoCastSelf(SPELL_CARBONATION);
                for (uint8 i = 0; i < FIZZY_BUBBLE_COUNT; ++i)
                {
                    Position pos = me->GetRandomNearPosition(20.0f);
                    pos.m_positionZ += frand(1.5f, 3.0f);
                    me->SummonCreature(NPC_FIZZY_BUBBLE, pos, TEMPSUMMON_TIMED_DESPAWN, 23s);
                }
                events.Repeat(35s, 48s);
                break;
            case EVENT_YEASTY_ADDS:
                for (uint8 i = 0; i < YEASTY_ADD_COUNT; ++i)
                    me->SummonCreature(NPC_YEASTY_BREW_ALEMENTAL, me->GetRandomNearPosition(frand(5.0f, 11.0f)), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                events.Repeat(30s);
                break;
            case EVENT_BUBBLE_SHIELD:
                if (me->HasAura(SPELL_BUBBLE_SHIELD))
                {
                    events.Repeat(10s);
                    break;
                }
                SummonBubbleShields();
                events.Repeat(30s);
                break;
            default:
                break;
        }
    }

private:
    void ApplyBrews()
    {
        DoCastSelf(_bubblingBrew ? SPELL_BUBBLING_BREW : SPELL_YEASTY_BREW, true);
        DoCastSelf(SPELL_FIZZY_BREW, true);
        DoCastSelf(_blackoutBrew ? SPELL_BLACKOUT_BREW : SPELL_BLOATING_BREW, true);
    }

    // Every bubble killed takes one stack of Bubble Shield away
    void SummonBubbleShields()
    {
        for (uint8 i = 0; i < BUBBLE_SHIELD_COUNT; ++i)
        {
            float const angle = float(M_PI) / 4.0f * i;
            Position const pos(me->GetPositionX() + 3.0f * std::cos(angle), me->GetPositionY() + 3.0f * std::sin(angle), me->GetPositionZ() + 8.0f, angle);
            if (me->SummonCreature(NPC_BUBBLE_SHIELD, pos, TEMPSUMMON_CORPSE_DESPAWN))
                me->AddAura(SPELL_BUBBLE_SHIELD, me);
        }
    }

    bool _bubblingBrew;
    bool _blackoutBrew;
};

// 65522 - Bubble Shield
struct npc_sb_bubble_shield : public ScriptedAI
{
    npc_sb_bubble_shield(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
        me->SetCanMelee(false);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (TempSummon* summon = me->ToTempSummon())
            if (Unit* summoner = summon->GetSummonerUnit())
                if (summoner->GetEntry() == NPC_YAN_ZHU)
                    summoner->RemoveAuraFromStack(SPELL_BUBBLE_SHIELD);
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 59799 - Fizzy Bubble
struct npc_sb_fizzy_bubble : public ScriptedAI
{
    npc_sb_fizzy_bubble(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        DoCastSelf(SPELL_FIZZY_BUBBLE_VISUAL, true);
    }

    // The clicker gets Fizzy Bubbles (npc_spellclick_spells), the bubble is used up
    void OnSpellClick(Unit* /*clicker*/, bool spellClickHandled) override
    {
        if (!spellClickHandled)
            return;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 106851 - Blackout Brew
class spell_yan_zhu_blackout_brew : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLACKOUT_DRUNK });
    }

    // Moving works the brew off, standing still makes it worse until the target blacks out
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->isMoving() || target->HasUnitMovementFlag(MOVEMENTFLAG_FALLING))
        {
            GetAura()->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE, false);
            return;
        }

        if (uint32(GetStackAmount()) + 1 >= GetSpellInfo()->StackAmount)
        {
            target->AddAura(SPELL_BLACKOUT_DRUNK, target);
            Remove(AURA_REMOVE_BY_EXPIRE);
            return;
        }

        GetAura()->ModStackAmount(1, AURA_REMOVE_BY_DEFAULT, false);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_yan_zhu_blackout_brew::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 114386 - Carbonation
class spell_yan_zhu_carbonation : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Players floating above the brew on a Fizzy Bubble are out of reach
        float const maxZ = GetCaster()->GetPositionZ() + 4.9f;
        targets.remove_if([maxZ](WorldObject* target) { return target->GetPositionZ() > maxZ; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yan_zhu_carbonation::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yan_zhu_carbonation::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_boss_yan_zhu()
{
    RegisterStormstoutBreweryCreatureAI(npc_sb_uncle_gao);
    RegisterStormstoutBreweryCreatureAI(boss_yan_zhu);
    RegisterStormstoutBreweryCreatureAI(npc_sb_bubble_shield);
    RegisterStormstoutBreweryCreatureAI(npc_sb_fizzy_bubble);
    RegisterSpellScript(spell_yan_zhu_blackout_brew);
    RegisterSpellScript(spell_yan_zhu_carbonation);
}
