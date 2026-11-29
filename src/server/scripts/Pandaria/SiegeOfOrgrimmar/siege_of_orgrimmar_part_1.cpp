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

// Siege of Orgrimmar - Vale of Eternal Sorrows trash, Lorewalker Cho and the pressure plate

#include "ScriptMgr.h"
#include "siege_of_orgrimmar.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"

namespace
{
    enum SOOPart1Texts
    {
        SAY_CHO_INTRO_1 = 0,
        SAY_CHO_INTRO_2 = 1,
        SAY_CHO_INTRO_3 = 2,
        SAY_CHO_INTRO_4 = 3,
        SAY_CHO_INTRO_5 = 4,
        SAY_CHO_INTRO_6 = 5  // when the raid engages the Fallen Pool Tenders
    };

    enum SOOPart1Spells
    {
        SPELL_COSMETIC_CHANNEL_1        = 147449, // on target, blue beam
        SPELL_COSMETIC_CHANNEL_2        = 147392, // on caster, big blue pool

        SPELL_LESSER_SHA_RESIDUE        = 147083,
        SPELL_LESSER_PURIFIED_RESIDUE   = 147155,

        SPELL_BUBBLE_SHIELD_1           = 147333,
        SPELL_BUBBLE_SHIELD_2           = 147450,
        SPELL_CORRUPTED_WATER           = 147351,
        SPELL_WATER_BOLT                = 147398,

        SPELL_RUSHING_WATERS            = 147185,
        SPELL_VORTEX                    = 147305,

        // Fragment of Pride
        SPELL_GROWING_PRIDE             = 145818,

        // Amalgamated Hubris
        SPELL_SHA_NOVA                  = 145989,

        // Vanity
        SPELL_SELF_ABSORBED             = 145861,

        // Zeal
        SPELL_ARROGANCE                 = 145941,
        SPELL_VANITY                    = 145942,
        SPELL_SHA_SMASH                 = 145944,

        // Pressure plate
        SPELL_PRESSURE_PLATE_BUTTON     = 147639
    };

    enum SOOPart1Events
    {
        EVENT_BUBBLE_SHIELD = 1,
        EVENT_CORRUPTED_WATER,
        EVENT_WATER_BOLT,
        EVENT_RUSHING_WATERS,
        EVENT_VORTEX,

        EVENT_CHO_TALK_INTRO_1,
        EVENT_CHO_TALK_INTRO_2,
        EVENT_CHO_TALK_INTRO_3,
        EVENT_CHO_TALK_INTRO_4,
        EVENT_CHO_TALK_INTRO_5,
        EVENT_CHO_TALK_INTRO_6,

        EVENT_GROWING_PRIDE,
        EVENT_SHA_NOVA,
        EVENT_SELF_ABSORBED,
        EVENT_SHA_SMASH,

        EVENT_CHECK_PUDDLE_HEALTH
    };

    enum SOOPart1Creatures
    {
        NPC_OOZE_CONTROLLER     = 73222,
        NPC_TORMENTED_INITIATE  = 73349,
        NPC_FALLEN_POOL_TENDER  = 73342
    };

    enum SOOPart1Actions
    {
        ACTION_CHO_TALK_INTRO           = 1,
        ACTION_CHO_TALK_INTRO_IMMERSEUS
    };

    enum SOOPart1Data
    {
        DATA_VANITY_ALIVE       = 1,
        DATA_ARROGANCE_ALIVE
    };

    // Initiates on the upper terrace channel into the ooze controller's pool
    constexpr float UPPER_TERRACE_MIN_Z = 250.0f;

    void SendAliveStateToZeal(Creature* me, uint32 type, bool alive)
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* zeal = instance->GetCreature(DATA_ZEAL))
                if (zeal->IsAIEnabled())
                    zeal->AI()->SetData(type, alive ? 1 : 0);
    }
}

// 73222 - Ooze Controller
struct npc_siege_of_orgrimmar_ooze_controller : public ScriptedAI
{
    npc_siege_of_orgrimmar_ooze_controller(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);

        ScriptedAI::InitializeAI();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        std::list<Creature*> initiates;
        me->GetCreatureListWithEntryInGrid(initiates, NPC_TORMENTED_INITIATE, 100.0f);
        for (Creature* initiate : initiates)
            if (initiate->IsAlive() && !initiate->IsInCombat() && initiate->GetPositionZ() > UPPER_TERRACE_MIN_Z)
                initiate->CastSpell(me, SPELL_COSMETIC_CHANNEL_1);

        DoCastSelf(SPELL_COSMETIC_CHANNEL_2);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 73349 - Tormented Initiate
struct npc_siege_of_orgrimmar_tormented_initiate : public ScriptedAI
{
    npc_siege_of_orgrimmar_tormented_initiate(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        StartCosmeticChannel();
    }

    void JustReachedHome() override
    {
        StartCosmeticChannel();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->CastStop();
        _events.ScheduleEvent(EVENT_BUBBLE_SHIELD, 5s, 30s);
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
                case EVENT_BUBBLE_SHIELD:
                    if (Creature* poolTender = me->FindNearestCreature(NPC_FALLEN_POOL_TENDER, 40.0f))
                        DoCast(poolTender, SPELL_BUBBLE_SHIELD_1);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void StartCosmeticChannel()
    {
        if (me->GetPositionZ() > UPPER_TERRACE_MIN_Z)
        {
            if (Creature* controller = me->FindNearestCreature(NPC_OOZE_CONTROLLER, 80.0f))
                DoCast(controller, SPELL_COSMETIC_CHANNEL_1);
        }
        else if (Creature* poolTender = me->FindNearestCreature(NPC_FALLEN_POOL_TENDER, 25.0f))
            DoCast(poolTender, SPELL_COSMETIC_CHANNEL_1);
    }

    EventMap _events;
};

// 73342 - Fallen Pool Tender
struct npc_siege_of_orgrimmar_fallen_pool_tender : public ScriptedAI
{
    npc_siege_of_orgrimmar_fallen_pool_tender(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        StartIdleVisuals();
    }

    void JustReachedHome() override
    {
        StartIdleVisuals();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_BUBBLE_SHIELD_2);

        _events.ScheduleEvent(EVENT_CORRUPTED_WATER, 8s, 15s);
        _events.ScheduleEvent(EVENT_WATER_BOLT, 1ms);

        TriggerLorewalkerChoIntro();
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
                case EVENT_WATER_BOLT:
                    DoCastVictim(SPELL_WATER_BOLT);
                    _events.Repeat(2s);
                    break;
                case EVENT_CORRUPTED_WATER:
                    DoCastAOE(SPELL_CORRUPTED_WATER);
                    _events.Repeat(40s, 60s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void StartIdleVisuals()
    {
        std::list<Creature*> initiates;
        me->GetCreatureListWithEntryInGrid(initiates, NPC_TORMENTED_INITIATE, 25.0f);
        for (Creature* initiate : initiates)
            if (initiate->IsAlive() && !initiate->IsInCombat())
                initiate->CastSpell(me, SPELL_COSMETIC_CHANNEL_1);

        DoCastSelf(SPELL_BUBBLE_SHIELD_2);
    }

    void TriggerLorewalkerChoIntro()
    {
        InstanceScript* instance = me->GetInstanceScript();
        if (!instance || instance->GetData(DATA_LOREWALKER_CHO_INTRO_IMMERSEUS) == DONE)
            return;

        instance->SetData(DATA_LOREWALKER_CHO_INTRO_IMMERSEUS, DONE);

        if (Creature* cho = instance->GetCreature(DATA_LOREWALKER_CHO_1))
            if (cho->IsAIEnabled())
                cho->AI()->DoAction(ACTION_CHO_TALK_INTRO_IMMERSEUS);
    }

    EventMap _events;
};

// 73191 - Aqueous Defender
struct npc_siege_of_orgrimmar_aqueous_defender : public ScriptedAI
{
    npc_siege_of_orgrimmar_aqueous_defender(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_RUSHING_WATERS, 8s, 15s);
        _events.ScheduleEvent(EVENT_VORTEX, 4s, 5500ms);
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
                case EVENT_RUSHING_WATERS:
                    DoCastSelf(SPELL_RUSHING_WATERS);
                    _events.Repeat(20s, 30s);
                    break;
                case EVENT_VORTEX:
                    DoCastVictim(SPELL_VORTEX);
                    _events.Repeat(7s, 7500ms);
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

// 73226, 73197 - Lesser Sha Puddle
struct npc_siege_of_orgrimmar_lesser_sha_puddle : public ScriptedAI
{
    npc_siege_of_orgrimmar_lesser_sha_puddle(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_LESSER_SHA_RESIDUE, true);
    }
};

// 73283, 73260 - Lesser Contaminated Puddle
struct npc_siege_of_orgrimmar_lesser_contaminated_puddle : public ScriptedAI
{
    npc_siege_of_orgrimmar_lesser_contaminated_puddle(Creature* creature) : ScriptedAI(creature), _isHealed(false) { }

    void Reset() override
    {
        _events.Reset();
        if (!_isHealed)
            _events.ScheduleEvent(EVENT_CHECK_PUDDLE_HEALTH, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_PUDDLE_HEALTH:
                    // Healed back to full by the raid: it purifies and grants the residue
                    if (me->IsFullHealth())
                    {
                        _isHealed = true;
                        DoCastAOE(SPELL_LESSER_PURIFIED_RESIDUE, true);
                        me->DespawnOrUnsummon(1s);
                    }
                    else
                        _events.Repeat(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _isHealed;
};

// 73330 - Lorewalker Cho (Vale of Eternal Sorrows)
struct npc_siege_of_orgrimmar_lorewalker_cho_1 : public ScriptedAI
{
    npc_siege_of_orgrimmar_lorewalker_cho_1(Creature* creature) : ScriptedAI(creature),
        _talkingIntro(false), _talkingIntroImmerseus(false), _pendingIntroImmerseus(false) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CHO_TALK_INTRO:
                if (_talkingIntro || _talkingIntroImmerseus)
                    break;

                _talkingIntro = true;
                _events.ScheduleEvent(EVENT_CHO_TALK_INTRO_1, 1s);
                break;
            case ACTION_CHO_TALK_INTRO_IMMERSEUS:
                if (_talkingIntroImmerseus)
                    break;

                // Both intros are played once per instance: queue this one behind the entrance intro
                if (_talkingIntro)
                {
                    _pendingIntroImmerseus = true;
                    break;
                }

                StartIntroImmerseus();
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
                case EVENT_CHO_TALK_INTRO_1:
                    Talk(SAY_CHO_INTRO_1);
                    _events.ScheduleEvent(EVENT_CHO_TALK_INTRO_2, 12s);
                    break;
                case EVENT_CHO_TALK_INTRO_2:
                    Talk(SAY_CHO_INTRO_2);
                    _events.ScheduleEvent(EVENT_CHO_TALK_INTRO_3, 12s);
                    break;
                case EVENT_CHO_TALK_INTRO_3:
                    Talk(SAY_CHO_INTRO_3);
                    _events.ScheduleEvent(EVENT_CHO_TALK_INTRO_4, 9s);
                    break;
                case EVENT_CHO_TALK_INTRO_4:
                    Talk(SAY_CHO_INTRO_4);
                    _events.ScheduleEvent(EVENT_CHO_TALK_INTRO_5, 12s);
                    break;
                case EVENT_CHO_TALK_INTRO_5:
                    Talk(SAY_CHO_INTRO_5);
                    _talkingIntro = false;
                    if (_pendingIntroImmerseus)
                        StartIntroImmerseus();
                    break;
                case EVENT_CHO_TALK_INTRO_6:
                    Talk(SAY_CHO_INTRO_6);
                    _talkingIntroImmerseus = false;
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartIntroImmerseus()
    {
        _pendingIntroImmerseus = false;
        _talkingIntroImmerseus = true;
        _events.ScheduleEvent(EVENT_CHO_TALK_INTRO_6, 1s);
    }

    EventMap _events;
    bool _talkingIntro;
    bool _talkingIntroImmerseus;
    bool _pendingIntroImmerseus;
};

// 72655 - Fragment of Pride
struct npc_siege_of_orgrimmar_fragment_of_pride : public ScriptedAI
{
    npc_siege_of_orgrimmar_fragment_of_pride(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_GROWING_PRIDE, 3s, 10s);
    }

    void JustDied(Unit* /*killer*/) override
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
        {
            switch (eventId)
            {
                case EVENT_GROWING_PRIDE:
                    DoCastAOE(SPELL_GROWING_PRIDE);
                    _events.Repeat(5s, 15s);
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

// 72658 - Amalgamated Hubris
struct npc_siege_of_orgrimmar_amalgamated_hubris : public ScriptedAI
{
    npc_siege_of_orgrimmar_amalgamated_hubris(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHA_NOVA, 5s, 10s);
    }

    void JustDied(Unit* /*killer*/) override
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
        {
            switch (eventId)
            {
                case EVENT_SHA_NOVA:
                    DoCastAOE(SPELL_SHA_NOVA);
                    _events.Repeat(10s, 20s);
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

// 72662 - Vanity
struct npc_siege_of_orgrimmar_vanity : public ScriptedAI
{
    npc_siege_of_orgrimmar_vanity(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetBoundingRadius(8.0f);
        me->SetCombatReach(8.0f);

        if (me->isDead())
            SendAliveStateToZeal(me, DATA_VANITY_ALIVE, false);
        else
            Reset();
    }

    void Reset() override
    {
        _events.Reset();
        SendAliveStateToZeal(me, DATA_VANITY_ALIVE, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SELF_ABSORBED, 3s, 7s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        SendAliveStateToZeal(me, DATA_VANITY_ALIVE, false);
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
                case EVENT_SELF_ABSORBED:
                    DoCastAOE(SPELL_SELF_ABSORBED);
                    _events.Repeat(10s, 12s);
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

// 72663 - Arrogance
struct npc_siege_of_orgrimmar_arrogance : public ScriptedAI
{
    npc_siege_of_orgrimmar_arrogance(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetBoundingRadius(8.0f);
        me->SetCombatReach(8.0f);

        if (me->isDead())
            SendAliveStateToZeal(me, DATA_ARROGANCE_ALIVE, false);
        else
            Reset();
    }

    void Reset() override
    {
        SendAliveStateToZeal(me, DATA_ARROGANCE_ALIVE, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        SendAliveStateToZeal(me, DATA_ARROGANCE_ALIVE, false);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

// 72661 - Zeal
struct npc_siege_of_orgrimmar_zeal : public ScriptedAI
{
    npc_siege_of_orgrimmar_zeal(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetBoundingRadius(8.0f);
        me->SetCombatReach(8.0f);

        if (me->isDead())
            SendZealDied();
        else
            Reset();
    }

    void Reset() override
    {
        _events.Reset();

        if (InstanceScript* instance = me->GetInstanceScript())
        {
            if (Creature* vanity = instance->GetCreature(DATA_VANITY))
                SetVanityBuff(vanity->IsAlive());

            if (Creature* arrogance = instance->GetCreature(DATA_ARROGANCE))
                SetArroganceBuff(arrogance->IsAlive());
        }
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHA_SMASH, 5s, 10s);

        if (me->HasAura(SPELL_VANITY))
            _events.ScheduleEvent(EVENT_SELF_ABSORBED, 5s, 10s);
    }

    void SetData(uint32 type, uint32 data) override
    {
        switch (type)
        {
            case DATA_VANITY_ALIVE:
                SetVanityBuff(data == 1);
                break;
            case DATA_ARROGANCE_ALIVE:
                SetArroganceBuff(data == 1);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        SendZealDied();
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
                case EVENT_SELF_ABSORBED:
                    DoCastAOE(SPELL_SELF_ABSORBED);
                    _events.Repeat(10s, 12s);
                    break;
                case EVENT_SHA_SMASH:
                    DoCastVictim(SPELL_SHA_SMASH);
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
    void SendZealDied()
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_ZEAL, DONE);
    }

    // While Vanity lives Zeal can cast Self-Absorbed
    void SetVanityBuff(bool apply)
    {
        if (!me->IsAlive())
            return;

        if (apply)
        {
            if (!me->HasAura(SPELL_VANITY))
                me->AddAura(SPELL_VANITY, me);
        }
        else
        {
            me->RemoveAurasDueToSpell(SPELL_VANITY);
            _events.CancelEvent(EVENT_SELF_ABSORBED);
        }
    }

    void SetArroganceBuff(bool apply)
    {
        if (!me->IsAlive())
            return;

        if (apply)
        {
            if (!me->HasAura(SPELL_ARROGANCE))
                me->AddAura(SPELL_ARROGANCE, me);
        }
        else
            me->RemoveAurasDueToSpell(SPELL_ARROGANCE);
    }

    EventMap _events;
};

// 9355 - Lorewalker Cho's intro at the entrance of the Vale of Eternal Sorrows
class at_soo_lorewalker_cho_intro : public AreaTriggerScript
{
public:
    at_soo_lorewalker_cho_intro() : AreaTriggerScript("at_soo_lorewalker_cho_intro") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance || instance->GetData(DATA_LOREWALKER_CHO_INTRO) == DONE)
            return true;

        instance->SetData(DATA_LOREWALKER_CHO_INTRO, DONE);

        if (Creature* cho = instance->GetCreature(DATA_LOREWALKER_CHO_1))
            if (cho->IsAIEnabled())
                cho->AI()->DoAction(ACTION_CHO_TALK_INTRO);

        return true;
    }
};

// 147626 - Pressure Plate (areatrigger): players standing on it get the button that opens the door
struct at_soo_pressure_plate : AreaTriggerAI
{
    at_soo_pressure_plate(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        if (!unit->HasAura(SPELL_PRESSURE_PLATE_BUTTON))
            unit->AddAura(SPELL_PRESSURE_PLATE_BUTTON, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_PRESSURE_PLATE_BUTTON);
    }
};

// 147626 - Pressure Plate
class spell_soo_pressure_plate : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (InstanceScript* instance = GetTarget()->GetInstanceScript())
            if (instance->GetData(DATA_PRESSURE_PLATE_EVENT) == DONE)
                Remove();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_soo_pressure_plate::HandleApply, EFFECT_0, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_siege_of_orgrimmar()
{
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_ooze_controller);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_tormented_initiate);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_fallen_pool_tender);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_aqueous_defender);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_lesser_sha_puddle);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_lesser_contaminated_puddle);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_lorewalker_cho_1);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_fragment_of_pride);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_amalgamated_hubris);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_vanity);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_arrogance);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_zeal);

    new at_soo_lorewalker_cho_intro();
    RegisterAreaTriggerAI(at_soo_pressure_plate);
    RegisterSpellScript(spell_soo_pressure_plate);
}
