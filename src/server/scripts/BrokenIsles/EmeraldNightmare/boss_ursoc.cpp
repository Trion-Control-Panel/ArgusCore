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

/*
 * Ursoc, the Emerald Nightmare.
 *
 * Overwhelm and Rend Flesh on the tanks. His energy fills to Focused Gaze: a player is marked, six seconds later
 * Ursoc charges him, hurting everyone he runs through (Momentum) and the whole raid on arrival (Barreling Impact,
 * weaker for every player he ran through). Roaring Cacophony is shared by the players around him; on Heroic and
 * Mythic every roar leaves a Nightmare Image that roars with him from then on, and on Mythic the images come to
 * life one by one. Blood Frenzy at 30% health, berserk after five minutes.
 *
 * Sources: 7.3.5 client data (spells, texts), the BigWigs module (timers), the LegionCore script (which spell
 * belongs to which step, the 10 yard width of the charge path, the miasma areatrigger).
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "CreatureAI.h"
#include "CreatureAIImpl.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "emerald_nightmare.h"

enum UrsocSpells
{
    SPELL_EMPTY_ENERGY              = 205270,
    SPELL_FEROCIOUS_YELL            = 204990,
    SPELL_BERSERK_URSOC             = 26662,
    SPELL_OVERWHELM                 = 197943,
    SPELL_REND_FLESH                = 197942, // the cast
    SPELL_REND_FLESH_DAMAGE         = 204859,
    SPELL_FOCUSED_GAZE              = 198006,
    SPELL_FOCUSED_GAZE_MARK         = 198102,
    SPELL_MOMENTUM                  = 198099,
    SPELL_MOMENTUM_DEBUFF           = 198108,
    SPELL_TRAMPLING_SLAM            = 199237,
    SPELL_BARRELING_IMPACT          = 198109,
    SPELL_ROARING_CACOPHONY         = 197969,
    SPELL_BLOOD_FRENZY              = 198388,

    // Heroic and Mythic
    SPELL_NIGHTMARE_IMAGE_SUMMON    = 197982,
    SPELL_NIGHTMARISH_CACOPHONY     = 197980,
    SPELL_NIGHTMARE_IMAGE_MIASMA    = 197960, // areatrigger 6134
    SPELL_NIGHTMARE_IMAGE_MORPH     = 204969,
    SPELL_MIASMA                    = 205611
};

enum UrsocEvents
{
    EVENT_ENERGY = 1,
    EVENT_OVERWHELM,
    EVENT_REND_FLESH,
    EVENT_BARRELING_MOMENTUM,
    EVENT_ROARING_CACOPHONY,
    EVENT_BERSERK_URSOC,

    // Nightmare Image
    EVENT_IMAGE_MIASMA,
    EVENT_IMAGE_HIDE
};

enum UrsocTexts
{
    SAY_URSOC_AGGRO             = 0,
    SAY_URSOC_FOCUSED_GAZE_WARN = 1,
    SAY_URSOC_FOCUSED_GAZE      = 2,
    SAY_URSOC_CACOPHONY         = 3,
    SAY_URSOC_DEATH             = 4,
    SAY_URSOC_BLOOD_FRENZY      = 5,
    SAY_URSOC_KILL              = 6
};

enum UrsocMisc
{
    POINT_BARRELING_MOMENTUM    = 1,

    ACTION_IMAGE_ROAR           = 1,
    ACTION_IMAGE_COME_ALIVE     = 2,

    DATA_MOMENTUM_HITS          = 1
};

float const MomentumPathWidth = 10.0f;
int32 const BloodFrenzyPct    = 30;

// 100497 - Ursoc
struct boss_ursoc : public BossAI
{
    boss_ursoc(Creature* creature) : BossAI(creature, DATA_URSOC), _energy(0.0f), _cacophonyCount(0), _momentumHits(0), _bloodFrenzy(false) { }

    void JustAppeared() override
    {
        me->SetMaxPower(POWER_ENERGY, 100);
        DoCastSelf(SPELL_EMPTY_ENERGY, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        Talk(SAY_URSOC_AGGRO);
        DoCastSelf(SPELL_FEROCIOUS_YELL, true);

        // the bar starts at 55 and fills in 40 seconds: the first Focused Gaze comes after 19
        _energy = 55.0f;
        me->SetPower(POWER_ENERGY, 55);
        _cacophonyCount = 0;
        _bloodFrenzy = false;

        events.ScheduleEvent(EVENT_ENERGY, 1s);
        events.ScheduleEvent(EVENT_OVERWHELM, 10s);
        events.ScheduleEvent(EVENT_REND_FLESH, 13s);
        events.ScheduleEvent(EVENT_ROARING_CACOPHONY, IsMythic() ? 20s : 40s);
        events.ScheduleEvent(EVENT_BERSERK_URSOC, 5min);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_URSOC_KILL);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_URSOC_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MIASMA);
        _JustDied();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MIASMA);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FOCUSED_GAZE);
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_bloodFrenzy && me->HealthBelowPctDamaged(BloodFrenzyPct, damage))
        {
            _bloodFrenzy = true;
            Talk(SAY_URSOC_BLOOD_FRENZY);
            DoCastSelf(SPELL_BLOOD_FRENZY, true);
        }
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_MOMENTUM_HITS ? _momentumHits : 0;
    }

    void FocusedGaze()
    {
        // not the tank if anyone else is there
        Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 80.0f, true);
        if (!target)
            target = SelectTarget(SelectTargetMethod::Random, 0, 80.0f, true);
        if (!target)
            return;

        _gazeTarget = target->GetGUID();
        DoCast(target, SPELL_FOCUSED_GAZE, true);
        DoCast(target, SPELL_FOCUSED_GAZE_MARK, true);
        Talk(SAY_URSOC_FOCUSED_GAZE_WARN, target);
        Talk(SAY_URSOC_FOCUSED_GAZE);
        events.ScheduleEvent(EVENT_BARRELING_MOMENTUM, 6s);
    }

    void BarrelingMomentum()
    {
        Player* target = ObjectAccessor::GetPlayer(*me, _gazeTarget);
        if (!target || !target->IsAlive())
            return;

        // everyone in his path is run over; each of them makes the impact at the end weaker
        _momentumHits = 0;
        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (player == target || !player->IsAlive() || player->IsGameMaster() || !player->IsInBetween(me, target, MomentumPathWidth))
                return;

            DoCast(player, SPELL_MOMENTUM, true);
            DoCast(player, SPELL_MOMENTUM_DEBUFF, true);
            ++_momentumHits;
        });

        DoCast(target, SPELL_TRAMPLING_SLAM, true);
        me->GetMotionMaster()->MoveCharge(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 40.0f, POINT_BARRELING_MOMENTUM);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_BARRELING_MOMENTUM)
            DoCastAOE(SPELL_BARRELING_IMPACT, true);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void RoaringCacophony()
    {
        Talk(SAY_URSOC_CACOPHONY);
        DoCastAOE(SPELL_ROARING_CACOPHONY);
        ++_cacophonyCount;

        if (IsHeroic() || IsMythic())
        {
            // the images that already stand roar with him, and this roar leaves a new one
            std::vector<Creature*> images;
            for (ObjectGuid const& guid : summons)
                if (Creature* image = ObjectAccessor::GetCreature(*me, guid))
                    if (image->GetEntry() == NPC_NIGHTMARE_IMAGE)
                        images.push_back(image);

            for (Creature* image : images)
                image->AI()->DoAction(ACTION_IMAGE_ROAR);

            // Mythic: from the third roar on, every other one brings the oldest image to life
            if (IsMythic() && _cacophonyCount > 2 && (_cacophonyCount % 2) == 1 && !images.empty())
                images.front()->AI()->DoAction(ACTION_IMAGE_COME_ALIVE);

            me->CastSpell(me->GetPosition(), SPELL_NIGHTMARE_IMAGE_SUMMON, true);
        }

        // 40 seconds between pairs of roars, 10 seconds inside a pair; Mythic opens with 20, 20
        Milliseconds next = (_cacophonyCount % 2) ? 10s : 30s;
        if (IsMythic())
            next = _cacophonyCount == 1 ? 20s : ((_cacophonyCount % 2) ? 30s : 10s);
        events.ScheduleEvent(EVENT_ROARING_CACOPHONY, next);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_ENERGY:
                events.ScheduleEvent(EVENT_ENERGY, 1s);
                if (_energy < 100.0f)
                {
                    _energy = std::min(100.0f, _energy + 2.5f);
                    me->SetPower(POWER_ENERGY, int32(_energy));
                    if (_energy >= 100.0f)
                        FocusedGaze();
                }
                break;
            case EVENT_BARRELING_MOMENTUM:
                BarrelingMomentum();
                _energy = 0.0f;
                me->SetPower(POWER_ENERGY, 0);
                break;
            case EVENT_OVERWHELM:
                DoCastVictim(SPELL_OVERWHELM);
                events.ScheduleEvent(EVENT_OVERWHELM, IsLFR() ? 20s : 10s);
                break;
            case EVENT_REND_FLESH:
                DoCastVictim(SPELL_REND_FLESH);
                events.ScheduleEvent(EVENT_REND_FLESH, 20s);
                break;
            case EVENT_ROARING_CACOPHONY:
                RoaringCacophony();
                break;
            case EVENT_BERSERK_URSOC:
                DoCastSelf(SPELL_BERSERK_URSOC, true);
                break;
            default:
                break;
        }
    }

private:
    float _energy;
    uint32 _cacophonyCount;
    uint32 _momentumHits;
    bool _bloodFrenzy;
    ObjectGuid _gazeTarget;
};

// 100576 - Nightmare Image
struct npc_ursoc_nightmare_image : public ScriptedAI
{
    npc_ursoc_nightmare_image(Creature* creature) : ScriptedAI(creature), _alive(false) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        DoCastSelf(SPELL_NIGHTMARE_IMAGE_MORPH, true);
        _events.ScheduleEvent(EVENT_IMAGE_MIASMA, 3s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_IMAGE_ROAR:
                if (_alive)
                    break;
                me->RemoveAurasDueToSpell(SPELL_NIGHTMARE_IMAGE_MORPH);
                DoCastAOE(SPELL_NIGHTMARISH_CACOPHONY);
                _events.ScheduleEvent(EVENT_IMAGE_HIDE, 4s);
                break;
            case ACTION_IMAGE_COME_ALIVE:
                _alive = true;
                _events.Reset();
                me->RemoveAreaTrigger(SPELL_NIGHTMARE_IMAGE_MIASMA);
                me->RemoveAurasDueToSpell(SPELL_NIGHTMARE_IMAGE_MIASMA);
                me->RemoveAurasDueToSpell(SPELL_NIGHTMARE_IMAGE_MORPH);
                me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        switch (_events.ExecuteEvent())
        {
            case EVENT_IMAGE_MIASMA:
                DoCastSelf(SPELL_NIGHTMARE_IMAGE_MIASMA, true);
                break;
            case EVENT_IMAGE_HIDE:
                DoCastSelf(SPELL_NIGHTMARE_IMAGE_MORPH, true);
                break;
            default:
                break;
        }

        if (_alive)
            UpdateVictim();
    }

private:
    EventMap _events;
    bool _alive;
};

// 197942 - Rend Flesh
class spell_ursoc_rend_flesh : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_REND_FLESH_DAMAGE });
    }

    // the cast only picks who stands in front of him; the wound itself is 204859, on his current target
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (Unit* victim = caster->GetVictim())
            caster->CastSpell(victim, SPELL_REND_FLESH_DAMAGE, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_ursoc_rend_flesh::HandleAfterCast);
    }
};

// 199237 - Trampling Slam
class spell_ursoc_trampling_slam : public SpellScript
{
    // weaker the further away the marked player stands, down to a tenth
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        float distance = GetCaster()->GetExactDist2d(GetHitUnit());
        SetHitDamage(int32(GetHitDamage() * (distance < 90.0f ? 1.0f - distance / 100.0f : 0.1f)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ursoc_trampling_slam::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 198109 - Barreling Impact
class spell_ursoc_barreling_impact : public SpellScript
{
    // reduced by the share of the raid he ran through, by 90% at most
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        uint32 players = std::max<uint32>(1, caster->GetMap()->GetPlayersCountExceptGMs());
        uint32 pct = std::min<uint32>(90, caster->AI()->GetData(DATA_MOMENTUM_HITS) * 100 / players);
        SetHitDamage(int32(CalculatePct(GetHitDamage(), 100 - pct)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ursoc_barreling_impact::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 197969 - Roaring Cacophony
class spell_ursoc_roaring_cacophony : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = targets.size();
    }

    // divided evenly among the players around him
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (_targetCount)
            SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ursoc_roaring_cacophony::CountTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_ursoc_roaring_cacophony::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    std::size_t _targetCount = 0;
};

// 197960 - Nightmare Image (miasma, areatrigger 6134)
struct at_ursoc_miasma : AreaTriggerAI
{
    at_ursoc_miasma(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_MIASMA, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_MIASMA, at->GetCasterGuid());
    }
};

void AddSC_boss_ursoc()
{
    RegisterEmeraldNightmareCreatureAI(boss_ursoc);
    RegisterEmeraldNightmareCreatureAI(npc_ursoc_nightmare_image);
    RegisterSpellScript(spell_ursoc_rend_flesh);
    RegisterSpellScript(spell_ursoc_trampling_slam);
    RegisterSpellScript(spell_ursoc_barreling_impact);
    RegisterSpellScript(spell_ursoc_roaring_cacophony);
    RegisterAreaTriggerAI(at_ursoc_miasma);
}
