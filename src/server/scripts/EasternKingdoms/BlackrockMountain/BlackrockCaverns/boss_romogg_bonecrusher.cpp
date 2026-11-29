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
#include "blackrock_caverns.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

enum Romogg
{
    YELL_AGGRO                      = 0,
    YELL_KILL                       = 1,
    YELL_SKULLCRACKER               = 2,
    YELL_DEATH                      = 3,
    EMOTE_CALL_FOR_HELP             = 4,
    EMOTE_SKULLCRACKER              = 5,
    SPELL_CALL_FOR_HELP             = 82137,
    SPELL_CHAINS_OF_WOE             = 75539,
    SPELL_QUAKE                     = 75272,
    SPELL_SKULLCRACKER              = 75543,
    SPELL_WOUNDING_STRIKE           = 75571,
    SPELL_BURROW_VISUAL             = 75379,
    EVENT_CHAINS_OF_WOE             = 1,
    EVENT_QUAKE                     = 2,
    EVENT_SKULLCRACKER              = 3,
    EVENT_WOUNDING_STRIKE           = 4,
    EVENT_ADD_ATTACK                = 5,
    TYPE_RAZ                        = 1,
    DATA_ROMOGG_DEAD                = 1,
    DATA_CRUSHING_BONES_AND_CRACKING_SKULLS = 2
};

Position const SummonPos = { 249.2639f, 949.1614f, 191.7866f, 3.141593f };

struct boss_romogg_bonecrusher : public BossAI
{
    boss_romogg_bonecrusher(Creature* creature) : BossAI(creature, DATA_ROMOGG_BONECRUSHER), _killedElementals(0)
    {
        me->SummonCreature(NPC_RAZ_THE_CRAZED, SummonPos, TEMPSUMMON_MANUAL_DESPAWN, 200s);
    }

    void Reset() override
    {
        _Reset();
        _killedElementals = 0;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(YELL_DEATH);

        if (Creature* raz = instance->GetCreature(DATA_RAZ_THE_CRAZED))
            if (raz->IsAIEnabled())
                raz->AI()->SetData(TYPE_RAZ, DATA_ROMOGG_DEAD);
    }

    void KilledUnit(Unit* who) override
    {
        if (who->GetTypeId() == TYPEID_PLAYER)
            Talk(YELL_KILL);
        else if (who->GetEntry() == NPC_ANGERED_EARTH)
            ++_killedElementals;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(YELL_AGGRO);
        Talk(EMOTE_CALL_FOR_HELP);
        DoCastSelf(SPELL_CALL_FOR_HELP);

        events.ScheduleEvent(EVENT_CHAINS_OF_WOE, 30s);
        events.ScheduleEvent(EVENT_WOUNDING_STRIKE, 16s);
        events.ScheduleEvent(EVENT_QUAKE, 24s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _DespawnAtEvade();
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_RAZ_THE_CRAZED)
            return;

        summons.Summon(summon);

        // A Quake keeps rupturing the ground, which raises the Angered Earth elementals
        if (summon->GetEntry() == NPC_QUAKE && !summon->HasAura(SPELL_BURROW_VISUAL))
            summon->CastSpell(summon, SPELL_BURROW_VISUAL, true);

        // Angered Earth rises out of the ground first and only attacks half a second later
        if (summon->GetEntry() == NPC_ANGERED_EARTH)
        {
            summon->SetReactState(REACT_PASSIVE);
            summon->SetCorpseDelay(5);
            _pendingAdds.push_back(summon->GetGUID());
            events.ScheduleEvent(EVENT_ADD_ATTACK, 500ms);
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_CRUSHING_BONES_AND_CRACKING_SKULLS)
            return _killedElementals >= 10 ? 1 : 0;

        return 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHAINS_OF_WOE:
                    Talk(YELL_SKULLCRACKER);
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastSelf(SPELL_CHAINS_OF_WOE);
                    events.ScheduleEvent(EVENT_SKULLCRACKER, 3s);
                    events.Repeat(35s);
                    break;
                case EVENT_SKULLCRACKER:
                    Talk(EMOTE_SKULLCRACKER);
                    DoCastSelf(SPELL_SKULLCRACKER);
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_QUAKE:
                    DoCastSelf(SPELL_QUAKE);
                    events.Repeat(24s);
                    break;
                case EVENT_WOUNDING_STRIKE:
                    DoCastVictim(SPELL_WOUNDING_STRIKE);
                    events.Repeat(13s, 14s);
                    break;
                case EVENT_ADD_ATTACK:
                    for (ObjectGuid const& guid : _pendingAdds)
                    {
                        if (Creature* add = ObjectAccessor::GetCreature(*me, guid))
                        {
                            add->SetReactState(REACT_AGGRESSIVE);
                            if (add->IsAIEnabled())
                                add->AI()->DoZoneInCombat();
                        }
                    }
                    _pendingAdds.clear();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _killedElementals;
    GuidVector _pendingAdds;
};

// 75272 - Quake: every player hit summons a Quake (75372) at his own position
class spell_romogg_quake : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_romogg_quake::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 75539 - Chains of Woe: the chains are summoned slightly above the ground
class spell_romogg_chains_of_woe : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        dest.RelocateOffset({ 0.0f, 0.0f, 1.6f, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_romogg_chains_of_woe::SetDest, EFFECT_0, TARGET_DEST_CASTER_FRONT);
    }
};

// 75464 - Chains of Woe: players are pulled to 3 yards from the chains, not on top of them
class spell_romogg_chains_of_woe_teleport_dest : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Position pos = dest._position;
        float const dist = 3.0f;
        float angle = pos.GetAbsoluteAngle(caster);
        pos.m_positionX += std::cos(angle) * dist;
        pos.m_positionY += std::sin(angle) * dist;
        pos.m_positionZ = caster->GetMap()->GetHeight(caster->GetPhaseShift(), pos.GetPositionX(), pos.GetPositionY(), caster->GetPositionZ() + 5.0f, true);
        dest.Relocate(pos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_romogg_chains_of_woe_teleport_dest::SetDest, EFFECT_0, TARGET_DEST_TARGET_RADIUS);
    }
};

// 82137 - Call for Help: nearby allies join the fight
class spell_romogg_call_for_help : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        if (Creature* creature = GetHitCreature())
            if (creature->IsAIEnabled() && !creature->IsInCombat())
                creature->AI()->DoZoneInCombat();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_romogg_call_for_help::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class achievement_crushing_bones_and_cracking_skulls : public AchievementCriteriaScript
{
    public:
        achievement_crushing_bones_and_cracking_skulls() : AchievementCriteriaScript("achievement_crushing_bones_and_cracking_skulls") { }

        bool OnCheck(Player* /*source*/, Unit* target) override
        {
            if (!target || !target->IsAIEnabled())
                return false;

            return target->GetAI()->GetData(DATA_CRUSHING_BONES_AND_CRACKING_SKULLS) != 0;
        }
};

void AddSC_boss_romogg_bonecrusher()
{
    RegisterBlackrockCavernsCreatureAI(boss_romogg_bonecrusher);
    RegisterSpellScript(spell_romogg_quake);
    RegisterSpellScript(spell_romogg_chains_of_woe);
    RegisterSpellScript(spell_romogg_chains_of_woe_teleport_dest);
    RegisterSpellScript(spell_romogg_call_for_help);
    new achievement_crushing_bones_and_cracking_skulls();
}
