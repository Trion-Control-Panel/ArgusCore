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
#include "blackwing_descent.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace BlackwingDescent
{
enum LordVictorNefarius
{
    // Spells
    SPELL_MOCKING_SHADOWS       = 91307,
    SPELL_TELEPORT_VISUAL_ONLY  = 41232,
    SPELL_SHADOW_WHIP           = 91304,

    // Texts
    SAY_INTRODUCTION            = 0,
    SAY_STOP_FEUD               = 1,
    SAY_PHASE_2                 = 2,
    SAY_CHIMAERON_LOST          = 3,
    SAY_ENTRANCE_INTRO_HEROIC   = 4,
    SAY_ENTRANCE_INTRO_NORMAL   = 5,
    SAY_MAGMAW_DEFEATED         = 6,
    SAY_OMNOTRON_DEFEATED       = 7,
    SAY_CHIMAERON_DEFEATED      = 8,
    SAY_ATRAMEDES_DEFEATED      = 9,
    SAY_MALORIAK_DEFEATED       = 10,

    // Actions (sent by boss_chimaeron)
    ACTION_STOP_FEUD            = 1,
    ACTION_ENTER_PHASE_2        = 2,
    ACTION_CHIMAERON_DEFEATED   = 3,

    // Events
    EVENT_INTRODUCE_CHIMAERON   = 1,
    EVENT_MOCKING_SHADOWS,
    EVENT_TALK_CHIMAERON_DIED,
    EVENT_TELEPORT_AWAY,
    EVENT_TALK_INTRO_NORMAL,
    EVENT_TALK_INTRO_HEROIC,
    EVENT_TALK_BOSS_DEFEATED
};

// 48964 - Lord Victor Nefarius (entrance, boss comments and heroic Chimaeron)
struct npc_bwd_lord_victor_nefarius : public NullCreatureAI
{
    npc_bwd_lord_victor_nefarius(Creature* creature) : NullCreatureAI(creature), _talkTextId(0) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetEntry() == BOSS_CHIMAERON)
        {
            _events.ScheduleEvent(EVENT_INTRODUCE_CHIMAERON, 4s);
            DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY);
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_BOSS_DEFEATED && !me->GetMap()->IsHeroic())
        {
            switch (data)
            {
                case DATA_MAGMAW:                   _talkTextId = SAY_MAGMAW_DEFEATED; break;
                case DATA_OMNOTRON_DEFENSE_SYSTEM:  _talkTextId = SAY_OMNOTRON_DEFEATED; break;
                case DATA_CHIMAERON:                _talkTextId = SAY_CHIMAERON_DEFEATED; break;
                case DATA_ATRAMEDES:                _talkTextId = SAY_ATRAMEDES_DEFEATED; break;
                case DATA_MALORIAK:                 _talkTextId = SAY_MALORIAK_DEFEATED; break;
                default:
                    return;
            }
            me->setActive(true);
            _events.ScheduleEvent(EVENT_TALK_BOSS_DEFEATED, 15s);
        }
        else if (type == DATA_HEROES_ENTERED_HALLS)
        {
            me->setActive(true);
            if (me->GetMap()->IsHeroic())
            {
                DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY);
                _events.ScheduleEvent(EVENT_TALK_INTRO_HEROIC, 3s);
            }
            else
                _events.ScheduleEvent(EVENT_TALK_INTRO_NORMAL, 12s);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENTER_PHASE_2:
                _events.ScheduleEvent(EVENT_MOCKING_SHADOWS, 1ms);
                break;
            case ACTION_CHIMAERON_DEFEATED:
                // Only sent on heroic difficulty
                me->RemoveAllAurasExceptType(SPELL_AURA_DUMMY);
                _events.Reset();
                _events.ScheduleEvent(EVENT_TALK_CHIMAERON_DIED, 2s + 500ms);
                break;
            case ACTION_STOP_FEUD:
                Talk(SAY_STOP_FEUD);
                DoCastSelf(SPELL_SHADOW_WHIP);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INTRODUCE_CHIMAERON:
                    Talk(SAY_INTRODUCTION);
                    break;
                case EVENT_MOCKING_SHADOWS:
                    Talk(SAY_PHASE_2);
                    DoCastSelf(SPELL_MOCKING_SHADOWS, true);
                    if (!me->HasAura(SPELL_MOCKING_SHADOWS))
                        me->AddAura(SPELL_MOCKING_SHADOWS, me);
                    break;
                case EVENT_TALK_CHIMAERON_DIED:
                    Talk(SAY_CHIMAERON_LOST);
                    _events.ScheduleEvent(EVENT_TELEPORT_AWAY, 6s);
                    break;
                case EVENT_TELEPORT_AWAY:
                    DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY);
                    me->DespawnOrUnsummon(2s);
                    break;
                case EVENT_TALK_INTRO_NORMAL:
                    Talk(SAY_ENTRANCE_INTRO_NORMAL);
                    me->setActive(false);
                    break;
                case EVENT_TALK_INTRO_HEROIC:
                    Talk(SAY_ENTRANCE_INTRO_HEROIC);
                    _events.ScheduleEvent(EVENT_TELEPORT_AWAY, 6s);
                    break;
                case EVENT_TALK_BOSS_DEFEATED:
                    Talk(_talkTextId);
                    me->setActive(false);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    uint8 _talkTextId;
};

enum DrakonidChainwielder
{
    // Events
    EVENT_OVERHEAD_SMASH = 1,
    EVENT_GRIEVOUS_WOUND,
    EVENT_CONSTRICTING_CHAINS,

    // Spells
    SPELL_OVERHEAD_SMASH        = 79580,
    SPELL_GRIEVOUS_WOUND        = 80051,
    SPELL_CONSTRICTING_CHAINS   = 79589
};

// 42649 - Drakonid Chainwielder
struct npc_bwd_drakonid_chainwielder : public ScriptedAI
{
    npc_bwd_drakonid_chainwielder(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_GRIEVOUS_WOUND, 9s);
        _events.ScheduleEvent(EVENT_OVERHEAD_SMASH, 12s);
        _events.ScheduleEvent(EVENT_CONSTRICTING_CHAINS, 42s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_OVERHEAD_SMASH)
            return;

        me->SetFacingToObject(summon);
        DoCast(summon, SPELL_OVERHEAD_SMASH);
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
                case EVENT_OVERHEAD_SMASH:
                    // The serverside summon spell of 4.3.4 (79578) is not in 7.3.5: summon the target marker directly
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                        DoSummon(NPC_OVERHEAD_SMASH, target->GetPosition(), 10s, TEMPSUMMON_TIMED_DESPAWN);
                    _events.Repeat(27s, 36s);
                    break;
                case EVENT_GRIEVOUS_WOUND:
                    DoCastVictim(SPELL_GRIEVOUS_WOUND);
                    _events.Repeat(22s, 25s);
                    break;
                case EVENT_CONSTRICTING_CHAINS:
                    DoCastAOE(SPELL_CONSTRICTING_CHAINS);
                    _events.Repeat(7s, 11s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

enum DwarvenSpirits
{
    // Spells
    SPELL_BESTOWAL_OF_THAURISSAN        = 80871,
    SPELL_BESTOWAL_OF_BURNINGEYE        = 80872,
    SPELL_BESTOWAL_OF_SHADOWFORGE       = 80873,
    SPELL_BESTOWAL_OF_ANVILRAGE         = 80874,
    SPELL_BESTOWAL_OF_IRONSTAR          = 80875,
    SPELL_BESTOWAL_OF_MOLTENFIST        = 80876,
    SPELL_BESTOWAL_OF_COREHAMMER        = 80877,
    SPELL_BESTOWAL_OF_ANGERFORGE        = 80878,
    SPELL_BURDEN_OF_THE_CROWN           = 80718,
    SPELL_CHAIN_LIGHTNING               = 80646,
    SPELL_STORMBOLT                     = 80648,
    SPELL_THUNDERCLAP                   = 80649,
    SPELL_WHIRLWIND                     = 80652,
    SPELL_AVATAR                        = 80645,
    SPELL_STONEBLOOD                    = 80655,
    SPELL_SHIELD_OF_LIGHT               = 80747,
    SPELL_EXECUTION_SENTENCE_SUMMON_1   = 80738,
    SPELL_EXECUTION_SENTENCE_SUMMON_2   = 80729,
    SPELL_EXECUTION_SENTENCE_DUMMY      = 85176,
    SPELL_EXECUTION_SENTENCE            = 80727,

    // Events
    EVENT_BURDEN_OF_THE_CROWN = 1,
    EVENT_CHAIN_LIGHTNING,
    EVENT_STORMBOLT,
    EVENT_THUNDERCLAP,
    EVENT_WHIRLWIND,
    EVENT_AVATAR,
    EVENT_STONEBLOOD,
    EVENT_SHIELD_OF_LIGHT,
    EVENT_EXECUTION_SENTENCE
};

struct DwarvenSpiritInfo
{
    uint32 Entry;
    uint32 InitialEvent;
    uint32 BestowalSpell;
    uint8 Group;
};

std::array<DwarvenSpiritInfo, 8> const DwarvenSpiritInfos =
{ {
    { NPC_SPIRIT_OF_COREHAMMER,     EVENT_BURDEN_OF_THE_CROWN,  SPELL_BESTOWAL_OF_COREHAMMER,   DWARVEN_SPIRIT_GROUP_LEFT  },
    { NPC_SPIRIT_OF_SHADOWFORGE,    EVENT_CHAIN_LIGHTNING,      SPELL_BESTOWAL_OF_SHADOWFORGE,  DWARVEN_SPIRIT_GROUP_LEFT  },
    { NPC_SPIRIT_OF_ANVILRAGE,      EVENT_STORMBOLT,            SPELL_BESTOWAL_OF_ANVILRAGE,    DWARVEN_SPIRIT_GROUP_LEFT  },
    { NPC_SPIRIT_OF_MOLTENFIST,     EVENT_THUNDERCLAP,          SPELL_BESTOWAL_OF_MOLTENFIST,   DWARVEN_SPIRIT_GROUP_LEFT  },
    { NPC_SPIRIT_OF_BURNINGEYE,     EVENT_WHIRLWIND,            SPELL_BESTOWAL_OF_BURNINGEYE,   DWARVEN_SPIRIT_GROUP_RIGHT },
    { NPC_SPIRIT_OF_THAURISSAN,     EVENT_AVATAR,               SPELL_BESTOWAL_OF_THAURISSAN,   DWARVEN_SPIRIT_GROUP_RIGHT },
    { NPC_SPIRIT_OF_ANGERFORGE,     EVENT_STONEBLOOD,           SPELL_BESTOWAL_OF_ANGERFORGE,   DWARVEN_SPIRIT_GROUP_RIGHT },
    { NPC_SPIRIT_OF_IRONSTAR,       EVENT_SHIELD_OF_LIGHT,      SPELL_BESTOWAL_OF_IRONSTAR,     DWARVEN_SPIRIT_GROUP_RIGHT }
} };

DwarvenSpiritInfo const* GetDwarvenSpiritInfoByEntry(uint32 entry)
{
    for (DwarvenSpiritInfo const& info : DwarvenSpiritInfos)
        if (info.Entry == entry)
            return &info;
    return nullptr;
}

DwarvenSpiritInfo const* GetDwarvenSpiritInfoByBestowal(uint32 spellId)
{
    for (DwarvenSpiritInfo const& info : DwarvenSpiritInfos)
        if (info.BestowalSpell == spellId)
            return &info;
    return nullptr;
}

// 43119, 43122, 43125, 43126, 43127, 43128, 43129, 43130 - Spirits of the Dwarven Council (they wake Atramedes' bell)
struct npc_bwd_dwarven_spirit : public ScriptedAI
{
    npc_bwd_dwarven_spirit(Creature* creature) : ScriptedAI(creature), _info(GetDwarvenSpiritInfoByEntry(creature->GetEntry())) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_info)
            _events.ScheduleEvent(_info->InitialEvent, 11s, 18s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        _events.Reset();

        if (_info)
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetData(DATA_RESET_DWARVEN_SPIRIT_GROUP, _info->Group);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        if (!_info)
            return;

        // The surviving spirits of the same council gain the ability of the fallen one
        DoCastAOE(_info->BestowalSpell);

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_DWARVEN_SPIRIT_DIED, _info->Group);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (DwarvenSpiritInfo const* fallen = GetDwarvenSpiritInfoByBestowal(spellInfo->Id))
            _events.ScheduleEvent(fallen->InitialEvent, 1s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_EXECUTION_SENTENCE_VISUAL)
            return;

        // The hammer slowly falls down onto its target
        summon->m_Events.AddEventAtOffset([summon]()
        {
            float const floorZ = summon->GetFloorZ();
            summon->GetMotionMaster()->LaunchMoveSpline([summon, floorZ](Movement::MoveSplineInit& init)
            {
                init.MoveTo(summon->GetPositionX(), summon->GetPositionY(), floorZ, false);
                init.SetVelocity(0.54f);
            });
        }, 2s + 500ms);
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_SHIELD_OF_LIGHT)
            return;

        _events.DelayEvents(1s + 100ms);
        _events.ScheduleEvent(EVENT_EXECUTION_SENTENCE, 1s);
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
                case EVENT_BURDEN_OF_THE_CROWN:
                    DoCastVictim(SPELL_BURDEN_OF_THE_CROWN);
                    _events.Repeat(31s);
                    break;
                case EVENT_CHAIN_LIGHTNING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 90.0f, true))
                        DoCast(target, SPELL_CHAIN_LIGHTNING);
                    _events.Repeat(10s, 11s);
                    break;
                case EVENT_STORMBOLT:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 30.0f, true))
                        DoCast(target, SPELL_STORMBOLT);
                    _events.Repeat(19s, 23s);
                    break;
                case EVENT_THUNDERCLAP:
                    if (me->GetVictim() && me->GetVictim()->IsWithinMeleeRange(me))
                    {
                        DoCastAOE(SPELL_THUNDERCLAP);
                        _events.Repeat(6s, 8s);
                    }
                    else
                        _events.Repeat(1s);
                    break;
                case EVENT_WHIRLWIND:
                    DoCastSelf(SPELL_WHIRLWIND);
                    _events.Repeat(34s, 36s);
                    break;
                case EVENT_AVATAR:
                    DoCastSelf(SPELL_AVATAR);
                    _events.Repeat(34s, 36s);
                    break;
                case EVENT_STONEBLOOD:
                    DoCastSelf(SPELL_STONEBLOOD);
                    _events.Repeat(19s, 23s);
                    break;
                case EVENT_SHIELD_OF_LIGHT:
                    DoCastSelf(SPELL_SHIELD_OF_LIGHT);
                    break;
                case EVENT_EXECUTION_SENTENCE:
                    if (me->GetVictim() && !me->GetVictim()->HasAura(SPELL_EXECUTION_SENTENCE))
                    {
                        DoCastVictim(SPELL_EXECUTION_SENTENCE_SUMMON_1);
                        DoCastVictim(SPELL_EXECUTION_SENTENCE_SUMMON_2);
                        DoCastVictim(SPELL_EXECUTION_SENTENCE);
                    }
                    _events.Repeat(34s, 36s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    DwarvenSpiritInfo const* _info;
};

// 204276 - Ancient Bell
struct go_bwd_ancient_bell : public GameObjectAI
{
    go_bwd_ancient_bell(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    void Reset() override
    {
        // Only usable once the Dwarven Council is defeated, and never again after Atramedes
        if (_instance->GetData(DATA_ATRAMEDES_INTRO) != DONE || _instance->GetBossState(DATA_ATRAMEDES) == DONE)
            me->SetFlag(GO_FLAG_NOT_SELECTABLE);
    }

    bool OnGossipHello(Player* /*player*/) override
    {
        if (me->HasFlag(GO_FLAG_NOT_SELECTABLE))
            return true;

        _instance->SetData(DATA_ATRAMEDES_INTRO, DONE);
        me->SendCustomAnim(0);
        me->SetFlag(GO_FLAG_NOT_SELECTABLE);
        if (Creature* column = _instance->GetCreature(DATA_COLUMN_OF_LIGHT))
            column->RemoveAllAuras();
        return true;
    }

private:
    InstanceScript* _instance;
};

// 80051 - Grievous Wound
class spell_bwd_grievous_wound : public AuraScript
{
    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        // Healed above 90%: the wound closes
        if (GetUnitOwner()->HealthAbovePct(90))
        {
            PreventDefaultAction();
            Remove(AURA_REMOVE_BY_ENEMY_SPELL);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_bwd_grievous_wound::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 80729 - Execution Sentence (visual summon)
class spell_bwd_execution_sentence_visual : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        dest.RelocateOffset({ 0.0f, 0.0f, 15.0f, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_bwd_execution_sentence_visual::SetDest, EFFECT_0, TARGET_DEST_TARGET_ENEMY);
    }
};

// 85176 - Execution Sentence (cleanup)
class spell_bwd_execution_sentence_dummy : public SpellScript
{
    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        Creature* creature = GetHitCreature();
        if (!creature)
            return;

        if (TempSummon* summon = creature->ToTempSummon())
            if (summon->GetSummonerGUID() == GetCaster()->GetGUID())
                summon->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_bwd_execution_sentence_dummy::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 80727 - Execution Sentence
class spell_bwd_execution_sentence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXECUTION_SENTENCE_DUMMY });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // The sentence was not carried out: remove the hammer and its marker
        AuraRemoveMode const mode = GetTargetApplication()->GetRemoveMode();
        if (mode == AURA_REMOVE_BY_CANCEL || mode == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->CastSpell(caster, SPELL_EXECUTION_SENTENCE_DUMMY, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_bwd_execution_sentence::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 80655 - Stoneblood
class spell_bwd_stoneblood : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        // Removes every effect placed on the spirit by players and their summons
        Unit* target = GetHitUnit();
        std::vector<std::pair<uint32, ObjectGuid>> aurasToRemove;
        for (auto const& [spellId, aurApp] : target->GetAppliedAuras())
        {
            Aura const* aura = aurApp->GetBase();
            if (Unit* caster = aura->GetCaster())
                if (caster->IsPlayer() || caster->IsSummon())
                    aurasToRemove.emplace_back(spellId, aura->GetCasterGUID());
        }

        for (auto const& [spellId, casterGuid] : aurasToRemove)
            target->RemoveAurasDueToSpell(spellId, casterGuid, 0, AURA_REMOVE_BY_ENEMY_SPELL);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_bwd_stoneblood::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 6583 - Blackwing Descent entrance
class at_bwd_intro : public OnlyOnceAreaTriggerScript
{
public:
    at_bwd_intro() : OnlyOnceAreaTriggerScript("at_bwd_intro") { }

    bool TryHandleOnce(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(DATA_ENTRANCE_INTRO, IN_PROGRESS);
        return true;
    }
};
}

void AddSC_blackwing_descent()
{
    using namespace BlackwingDescent;
    RegisterBlackwingDescentCreatureAI(npc_bwd_lord_victor_nefarius);
    RegisterBlackwingDescentCreatureAI(npc_bwd_drakonid_chainwielder);
    RegisterBlackwingDescentCreatureAI(npc_bwd_dwarven_spirit);
    RegisterGameObjectAI(go_bwd_ancient_bell);
    RegisterSpellScript(spell_bwd_grievous_wound);
    RegisterSpellScript(spell_bwd_execution_sentence_visual);
    RegisterSpellScript(spell_bwd_execution_sentence_dummy);
    RegisterSpellScript(spell_bwd_execution_sentence);
    RegisterSpellScript(spell_bwd_stoneblood);
    new at_bwd_intro();
}
