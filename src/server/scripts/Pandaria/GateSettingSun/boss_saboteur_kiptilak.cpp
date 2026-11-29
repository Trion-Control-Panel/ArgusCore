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
#include "gate_setting_sun.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum KiptilakSpells
{
    SPELL_PLANT_EXPLOSIVE           = 107187,
    SPELL_SABOTAGE                  = 107268,
    SPELL_SABOTAGE_EXPLOSION        = 113645,
    SPELL_PLAYER_EXPLOSION          = 113654,
    SPELL_MUNITION_STABLE           = 109987,
    SPELL_MUNITION_EXPLOSION        = 107153,
    SPELL_MUNITION_EXPLOSION_AURA   = 120551
};

enum KiptilakEvents
{
    EVENT_EXPLOSIVES                = 1,
    EVENT_SABOTAGE,

    // Explosion bunny
    EVENT_CHECK_MUNITIONS
};

enum KiptilakMisc
{
    POINT_BUNNY_END                 = 1
};

// Area of Kip'tilak's room where the explosives are planted
constexpr float ExplosivesMinX = 702.0f;
constexpr float ExplosivesMaxX = 740.0f;
constexpr float ExplosivesMinY = 2292.0f;
constexpr float ExplosivesMaxY = 2320.0f;
constexpr float ExplosivesZ = 388.5f;

static void DetonateMunition(Creature* munition)
{
    munition->RemoveAurasDueToSpell(SPELL_MUNITION_STABLE);
    munition->CastSpell(munition, SPELL_MUNITION_EXPLOSION, true);
    munition->DespawnOrUnsummon(2s);
}

// 56906 - Saboteur Kip'tilak
struct boss_saboteur_kiptilak : public BossAI
{
    boss_saboteur_kiptilak(Creature* creature) : BossAI(creature, BOSS_KIPTILAK), _worldInFlamesCount(0) { }

    void Reset() override
    {
        _Reset();
        _worldInFlamesCount = 0;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        events.ScheduleEvent(EVENT_EXPLOSIVES, 7500ms, 10s);
        events.ScheduleEvent(EVENT_SABOTAGE, 22500ms, 30s);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // His own munitions do not hurt him
        if (attacker)
        {
            switch (attacker->GetEntry())
            {
                case NPC_EXPLOSION_BUNNY_N_M:
                case NPC_EXPLOSION_BUNNY_S_M:
                case NPC_EXPLOSION_BUNNY_E_M:
                case NPC_EXPLOSION_BUNNY_W_M:
                case NPC_EXPLOSION_BUNNY_N_P:
                case NPC_EXPLOSION_BUNNY_S_P:
                case NPC_EXPLOSION_BUNNY_E_P:
                case NPC_EXPLOSION_BUNNY_W_P:
                    damage = 0;
                    return;
                default:
                    break;
            }
        }

        // World in Flames: at 70% and 30% every planted munition goes off at once
        if (_worldInFlamesCount >= 2 || damage >= me->GetHealth())
            return;

        if (me->HealthBelowPctDamaged(_worldInFlamesCount == 0 ? 70 : 30, damage))
        {
            ++_worldInFlamesCount;
            DetonateAllMunitions();
        }
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);

        if (summon->GetEntry() == NPC_STABLE_MUNITION)
            summon->AddAura(SPELL_MUNITION_STABLE, summon);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_EXPLOSIVES:
            {
                uint32 count = urand(1, 3);
                for (uint32 i = 0; i < count; ++i)
                {
                    Position pos(frand(ExplosivesMinX, ExplosivesMaxX), frand(ExplosivesMinY, ExplosivesMaxY), ExplosivesZ);
                    me->CastSpell(pos, SPELL_PLANT_EXPLOSIVE, true);
                }
                events.ScheduleEvent(EVENT_EXPLOSIVES, 7500ms, 12500ms);
                break;
            }
            case EVENT_SABOTAGE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                    DoCast(target, SPELL_SABOTAGE, true);
                events.ScheduleEvent(EVENT_SABOTAGE, 22500ms, 30s);
                break;
            default:
                break;
        }
    }

private:
    void DetonateAllMunitions()
    {
        std::list<Creature*> munitions;
        me->GetCreatureListWithEntryInGrid(munitions, NPC_STABLE_MUNITION, 100.0f);
        for (Creature* munition : munitions)
            if (munition->HasAura(SPELL_MUNITION_STABLE))
                DetonateMunition(munition);
    }

    uint8 _worldInFlamesCount;
};

// 56911, 56918, 56919, 56920, 59205, 59206, 59207, 59208 - Mantid Munitions
// The blast wave of an explosion: rolls 40 yards in one direction and sets off every munition on its way
struct npc_munition_explosion_bunny : public ScriptedAI
{
    npc_munition_explosion_bunny(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        float orientation = 0.0f;
        switch (me->GetEntry())
        {
            case NPC_EXPLOSION_BUNNY_S_M:
            case NPC_EXPLOSION_BUNNY_S_P:
                orientation = float(M_PI);
                break;
            case NPC_EXPLOSION_BUNNY_E_M:
            case NPC_EXPLOSION_BUNNY_E_P:
                orientation = 4.71f;
                break;
            case NPC_EXPLOSION_BUNNY_W_M:
            case NPC_EXPLOSION_BUNNY_W_P:
                orientation = 1.57f;
                break;
            default:
                break;
        }

        float x = me->GetPositionX() + 40.0f * std::cos(orientation);
        float y = me->GetPositionY() + 40.0f * std::sin(orientation);
        me->GetMotionMaster()->MovePoint(POINT_BUNNY_END, x, y, me->GetPositionZ(), false);
        me->AddAura(SPELL_MUNITION_EXPLOSION_AURA, me);
        _events.ScheduleEvent(EVENT_CHECK_MUNITIONS, 1s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_BUNNY_END)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_CHECK_MUNITIONS)
            return;

        if (Creature* munition = me->FindNearestCreature(NPC_STABLE_MUNITION, 2.0f))
            if (munition->HasAura(SPELL_MUNITION_STABLE))
                DetonateMunition(munition);

        _events.ScheduleEvent(EVENT_CHECK_MUNITIONS, 500ms);
    }

private:
    EventMap _events;
};

// 120552 - Mantid Munition Explosion (periodic damage of the blast wave)
// The wave never hurts whoever set it off
class spell_kiptilak_munitions_explosion : public SpellScript
{
    PrepareSpellScript(spell_kiptilak_munitions_explosion);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        TempSummon* bunny = GetCaster()->ToTempSummon();
        if (!bunny)
        {
            targets.clear();
            return;
        }

        Unit* summoner = bunny->GetSummonerUnit();
        targets.remove_if([summoner](WorldObject* target)
        {
            return !summoner || target == summoner;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kiptilak_munitions_explosion::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 107268 - Sabotage
class spell_kiptilak_sabotage : public AuraScript
{
    PrepareAuraScript(spell_kiptilak_sabotage);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PLAYER_EXPLOSION, SPELL_SABOTAGE_EXPLOSION });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Only a bomb that ran its full fuse explodes
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_PLAYER_EXPLOSION, true);
        target->CastSpell(target, SPELL_SABOTAGE_EXPLOSION, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_kiptilak_sabotage::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_saboteur_kiptilak()
{
    RegisterGateSettingSunCreatureAI(boss_saboteur_kiptilak);
    RegisterGateSettingSunCreatureAI(npc_munition_explosion_bunny);
    RegisterSpellScript(spell_kiptilak_munitions_explosion);
    RegisterSpellScript(spell_kiptilak_sabotage);
}
