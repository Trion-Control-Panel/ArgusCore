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
#include "deadmines.h"
#include "DB2Stores.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

enum RipsnarlSpells
{
    SPELL_GO_FOR_THE_THROAT         = 88836,
    SPELL_SWIPE                     = 88839,
    SPELL_THIRST_FOR_BLOOD          = 88736,
    SPELL_FOG_AURA                  = 89247,
    SPELL_BUNNY_AURA                = 88755,
    SPELL_FOG                       = 88768,
    SPELL_SUMMON_VAPOR              = 88831,

    // Vapor
    SPELL_CONDENSE                  = 92016,
    SPELL_CONDENSE_2                = 92020,
    SPELL_CONDENSE_3                = 92029,
    SPELL_CONDENSATION              = 92013,
    SPELL_CONDENSING_VAPOR          = 92008,
    SPELL_SWIRLING_VAPOR            = 92007,
    SPELL_FREEZING_VAPOR            = 92011,
    SPELL_COALESCE                  = 92042
};

enum RipsnarlEvents
{
    EVENT_SWIPE                     = 1,
    EVENT_FLEE_TO_FOG,
    EVENT_SUMMON_VAPOR,
    EVENT_VANISH,
    EVENT_UPDATE_FOG,
    EVENT_GO_FOR_THE_THROAT,
    EVENT_THIRST_FOR_BLOOD,
    EVENT_SHOW_UP,

    // Vapor
    EVENT_CONDENSING_VAPOR,
    EVENT_SWIRLING_VAPOR,
    EVENT_FREEZING_VAPOR,
    EVENT_COALESCE
};

enum RipsnarlTexts
{
    SAY_DEATH                       = 0,
    SAY_KILL                        = 1,
    SAY_FOG_1                       = 2,
    SAY_FOG_2                       = 3,
    SAY_SPELL_1                     = 4,
    SAY_AUUUU                       = 6,
    SAY_AGGRO                       = 7
};

enum RipsnarlMisc
{
    ACHIEVEMENT_ITS_FROST_DAMAGE    = 5369,
    DATA_VAPOR_CAST_COALESCE        = 1,
    ACTION_VAPOR_KILLED             = 1,
    VAPORS_TO_SHOW_UP               = 4,
    COALESCE_FOR_ACHIEVEMENT        = 3
};

Position const FinalVaporSpawnPos[] =
{
    { -70.59f, -820.57f, 40.56f, 6.28f },
    { -55.73f, -815.84f, 41.97f, 3.85f },
    { -55.73f, -825.54f, 41.99f, 2.60f }
};

// 47626 - Admiral Ripsnarl
struct boss_admiral_ripsnarl : public BossAI
{
    boss_admiral_ripsnarl(Creature* creature) : BossAI(creature, BOSS_ADMIRAL_RIPSNARL), _vaporsKilled(0), _coalesceCount(0), _below75(false),
        _below50(false), _below25(false), _below10(false), _vanished(false) { }

    void Reset() override
    {
        _Reset();
        _vaporsKilled = 0;
        _coalesceCount = 0;
        _below75 = false;
        _below50 = false;
        _below25 = false;
        _below10 = false;
        ShowUp();
        SetFog(false);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FOG_AURA);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_THIRST_FOR_BLOOD, 0s);
        events.ScheduleEvent(EVENT_SWIPE, 10s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_GO_FOR_THE_THROAT, 10s);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        if (summon->GetEntry() == NPC_VAPOR)
        {
            DoZoneInCombat(summon);
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                summon->AI()->AttackStart(target);
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ShowUp();
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        SetFog(false);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FOG_AURA);

        // "Captain" Cookie comes out once the Admiral is dead; only bring him in if the world database has no spawn of him
        if (!instance->GetCreature(BOSS_CAPTAIN_COOKIE))
            me->GetMap()->SummonCreature(NPC_CAPTAIN_COOKIE, CaptainCookieSpawnPos);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_VAPOR_KILLED)
            return;

        if (_vanished && ++_vaporsKilled == VAPORS_TO_SHOW_UP)
            events.RescheduleEvent(EVENT_SHOW_UP, 1s);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != DATA_VAPOR_CAST_COALESCE || !value || _coalesceCount >= COALESCE_FOR_ACHIEVEMENT)
            return;

        if (++_coalesceCount < COALESCE_FOR_ACHIEVEMENT || !IsHeroic())
            return;

        AchievementEntry const* achievement = sAchievementStore.LookupEntry(ACHIEVEMENT_ITS_FROST_DAMAGE);
        if (!achievement)
            return;

        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsWithinDist(me, 300.0f))
                    player->CompletedAchievement(achievement);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_below75 && me->HealthBelowPctDamaged(75, damage))
        {
            _below75 = true;
            Talk(SAY_FOG_1);
            if (Creature* bunny = me->SummonCreature(NPC_GENERAL_PURPOSE_BUNNY_JMF, me->GetPosition()))
            {
                bunny->AddAura(SPELL_BUNNY_AURA, bunny);
                bunny->AddAura(SPELL_FOG_AURA, bunny);
            }
            SetFog(true);
            events.ScheduleEvent(EVENT_VANISH, 1s);
            events.ScheduleEvent(EVENT_UPDATE_FOG, 100ms);
        }
        else if (!_below50 && me->HealthBelowPctDamaged(50, damage))
        {
            _below50 = true;
            Talk(SAY_FOG_1);
            events.ScheduleEvent(EVENT_VANISH, 500ms);
        }
        else if (!_below25 && me->HealthBelowPctDamaged(25, damage))
        {
            _below25 = true;
            Talk(SAY_FOG_1);
            events.ScheduleEvent(EVENT_VANISH, 500ms);
        }
        else if (!_below10 && IsHeroic() && me->HealthBelowPctDamaged(10, damage))
        {
            _below10 = true;
            for (Position const& pos : FinalVaporSpawnPos)
                me->SummonCreature(NPC_VAPOR, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SWIPE:
                DoCastVictim(SPELL_SWIPE);
                events.Repeat(3s);
                break;
            case EVENT_UPDATE_FOG:
                instance->DoCastSpellOnPlayers(SPELL_FOG_AURA);
                break;
            case EVENT_GO_FOR_THE_THROAT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 100.0f, true))
                    DoCast(target, SPELL_GO_FOR_THE_THROAT);
                events.Repeat(10s);
                break;
            case EVENT_THIRST_FOR_BLOOD:
                DoCastSelf(SPELL_THIRST_FOR_BLOOD);
                break;
            case EVENT_VANISH:
                events.CancelEvent(EVENT_GO_FOR_THE_THROAT);
                events.CancelEvent(EVENT_SWIPE);
                me->RemoveAurasDueToSpell(SPELL_THIRST_FOR_BLOOD);
                if (_vaporsKilled > 0)
                    Talk(SAY_FOG_2);
                else if (Unit* victim = me->GetVictim())
                {
                    Talk(SAY_SPELL_1);
                    DoCast(victim, SPELL_GO_FOR_THE_THROAT, true);
                }
                me->SetVisible(false);
                _vanished = true;
                _vaporsKilled = 0;
                events.ScheduleEvent(EVENT_FLEE_TO_FOG, 100ms);
                break;
            case EVENT_FLEE_TO_FOG:
                me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->SetUnitFlag(UNIT_FLAG_PACIFIED);
                me->SetUninteractible(true);
                me->DoFleeToGetAssistance();
                Talk(SAY_AUUUU);
                events.RescheduleEvent(EVENT_SUMMON_VAPOR, 1s);
                events.RescheduleEvent(EVENT_SHOW_UP, 25s);
                break;
            case EVENT_SHOW_UP:
                ShowUp();
                events.CancelEvent(EVENT_SUMMON_VAPOR);
                events.ScheduleEvent(EVENT_SWIPE, 1s);
                if (IsHeroic())
                    events.ScheduleEvent(EVENT_GO_FOR_THE_THROAT, 3s);
                events.ScheduleEvent(EVENT_THIRST_FOR_BLOOD, 0s);
                if (Unit* victim = me->SelectVictim())
                    AttackStart(victim);
                break;
            case EVENT_SUMMON_VAPOR:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    me->CastSpell(target, SPELL_SUMMON_VAPOR, true);
                events.Repeat(3500ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Pacified while hidden in the fog, but he still has to summon his vapors
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

private:
    void ShowUp()
    {
        _vanished = false;
        me->SetVisible(true);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveUnitFlag(UNIT_FLAG_PACIFIED);
        me->SetUninteractible(false);
    }

    void SetFog(bool apply)
    {
        std::list<Creature*> bunnies;
        me->GetCreatureListWithEntryInGrid(bunnies, NPC_GENERAL_PURPOSE_BUNNY_L2, 100.0f);
        for (Creature* bunny : bunnies)
        {
            if (!bunny->IsAlive())
                continue;

            if (apply)
                bunny->AddAura(SPELL_FOG, bunny);
            else
                bunny->RemoveAurasDueToSpell(SPELL_FOG);
        }
    }

    uint8 _vaporsKilled;
    uint8 _coalesceCount;
    bool _below75;
    bool _below50;
    bool _below25;
    bool _below10;
    bool _vanished;
};

// 47714 - Vapor
struct npc_vapor : public ScriptedAI
{
    npc_vapor(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _form1(false), _form2(false), _form3(false) { }

    void Reset() override
    {
        _events.Reset();
        _form1 = false;
        _form2 = false;
        _form3 = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (IsHeroic())
            me->AddAura(SPELL_CONDENSATION, me);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* ripsnarl = _instance ? _instance->GetCreature(BOSS_ADMIRAL_RIPSNARL) : nullptr)
            if (ripsnarl->IsAIEnabled())
                ripsnarl->AI()->DoAction(ACTION_VAPOR_KILLED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        // Condensation (heroic) grows the vapor through three forms, the transforms come from the Condense auras themselves
        if (!_form1 && me->HasAura(SPELL_CONDENSE))
        {
            _form1 = true;
            _events.ScheduleEvent(EVENT_CONDENSING_VAPOR, 2s);
        }
        else if (!_form2 && me->HasAura(SPELL_CONDENSE_2))
        {
            _form2 = true;
            _events.CancelEvent(EVENT_CONDENSING_VAPOR);
            _events.ScheduleEvent(EVENT_SWIRLING_VAPOR, 2s);
        }
        else if (!_form3 && me->HasAura(SPELL_CONDENSE_3))
        {
            _form3 = true;
            _events.CancelEvent(EVENT_SWIRLING_VAPOR);
            _events.ScheduleEvent(EVENT_FREEZING_VAPOR, 2s);
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CONDENSING_VAPOR:
                    DoCastVictim(SPELL_CONDENSING_VAPOR);
                    _events.Repeat(3500ms);
                    break;
                case EVENT_SWIRLING_VAPOR:
                    DoCastVictim(SPELL_SWIRLING_VAPOR);
                    _events.Repeat(3500ms);
                    break;
                case EVENT_FREEZING_VAPOR:
                    DoCastVictim(SPELL_FREEZING_VAPOR);
                    _events.ScheduleEvent(EVENT_COALESCE, 5s);
                    break;
                case EVENT_COALESCE:
                    DoCastVictim(SPELL_COALESCE);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _form1;
    bool _form2;
    bool _form3;
};

// 92042 - Coalesce
class spell_coalesce_achievement : public SpellScript
{
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        InstanceScript* instance = caster ? caster->GetInstanceScript() : nullptr;
        if (!instance)
            return;

        if (Creature* ripsnarl = instance->GetCreature(BOSS_ADMIRAL_RIPSNARL))
            if (ripsnarl->IsAIEnabled())
                ripsnarl->AI()->SetData(DATA_VAPOR_CAST_COALESCE, 1);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_coalesce_achievement::HandleAfterCast);
    }
};

void AddSC_boss_admiral_ripsnarl()
{
    RegisterDeadminesCreatureAI(boss_admiral_ripsnarl);
    RegisterDeadminesCreatureAI(npc_vapor);
    RegisterSpellScript(spell_coalesce_achievement);
}
