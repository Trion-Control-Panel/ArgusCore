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
#include "bastion_of_twilight.h"
#include "Containers.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum HalfusSpells
{
    // Halfus Wyrmbreaker
    SPELL_FRENZIED_ASSAULT      = 83693,
    SPELL_MALEVOLENT_STRIKES    = 39171,
    SPELL_SHADOW_NOVA           = 83703,
    SPELL_PARALYSIS             = 84030,
    SPELL_FURIOUS_ROAR          = 83710,
    SPELL_SHADOW_WRAPPED        = 83952,

    // Proto-Behemoth
    SPELL_DRAGONS_VENGEANCE     = 87683,
    SPELL_DANCING_FLAMES        = 84106,
    SPELL_SUPERHEATED_BREATH    = 83956,
    SPELL_FIREBALL              = 86058,
    SPELL_FIREBALL_SLOW         = 83862,
    SPELL_FIREBALL_BARRAGE      = 83706,
    SPELL_FIREBALL_BARRAGE_FAST = 83720,
    SPELL_FIREBALL_BARRAGE_SLOW = 83733,
    SPELL_SCORCHING_BREATH      = 83707,

    // Enslaved dragons
    SPELL_UNRESPONSIVE_DRAGON   = 86003,
    SPELL_UNRESPONSIVE_WHELP    = 86022,
    SPELL_NETHER_BLINDNESS      = 83611,
    SPELL_STONE_TOUCH           = 83603,
    SPELL_CYCLONE_WINDS         = 83612,
    SPELL_TIME_DILATION         = 83601,
    SPELL_ATROPHIC_POISON       = 83609,
    SPELL_BIND_WILL             = 84246
};

enum HalfusEvents
{
    // Halfus Wyrmbreaker
    EVENT_SHADOW_NOVA = 1,
    EVENT_FURIOUS_ROAR,
    EVENT_RESET_ACHIEVEMENT,
    EVENT_BERSERK,

    // Proto-Behemoth
    EVENT_FIREBALL,
    EVENT_FIREBALL_BARRAGE,
    EVENT_SCORCHING_BREATH,

    // Enslaved dragons
    EVENT_LIFTOFF,
    EVENT_CAST_DEBUFF,
    EVENT_BIND_TO_HALFUS_WILL,
    EVENT_MOVE_OUT_OF_CAGE,
    EVENT_ENGAGE_WITH_PLAYERS
};

enum HalfusActions
{
    ACTION_ORPHANED_EMERALD_WHELP_KILLED = 1
};

enum HalfusTexts
{
    SAY_AGGRO                   = 0,
    SAY_SLAY                    = 1,
    SAY_ANNOUNCE_BIND_DRAGON    = 2,
    SAY_ANNOUNCE_FURIOUS_ROAR   = 3
};

struct HalfusEncounterDragon
{
    uint32 DataType;
    uint32 EncounterEntry;
};

static constexpr HalfusEncounterDragon HalfusDragonData[] =
{
    { DATA_SLATE_DRAGON,    NPC_SLATE_DRAGON_ENCOUNTER  },
    { DATA_NETHER_SCION,    NPC_NETHER_SCION_ENCOUNTER  },
    { DATA_STORM_RIDER,     NPC_STORM_RIDER_ENCOUNTER   },
    { DATA_TIME_WARDEN,     NPC_TIME_WARDEN_ENCOUNTER   }
};

static constexpr uint8 OrphanedEmeraldWhelpPackSize = 8;

// 44600 - Halfus Wyrmbreaker
struct boss_halfus_wyrmbreaker : public BossAI
{
    boss_halfus_wyrmbreaker(Creature* creature) : BossAI(creature, BOSS_HALFUS_WYRMBREAKER), _announcedWhelpBinding(false), _furiousRoarEnabled(false),
        _theOnlyEscapeState(NOT_STARTED), _furiousRoarCount(0) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        // The dragons that are active for this lockout empower Halfus
        uint8 activeDragonFlags = uint8(instance->GetData(DATA_ACTIVE_DRAGON_FLAGS));
        if ((activeDragonFlags & DRAGON_FLAG_SLATE_DRAGON) != 0)
            DoCastSelf(SPELL_MALEVOLENT_STRIKES, true);

        if ((activeDragonFlags & DRAGON_FLAG_NETHER_SCION) != 0)
            DoCastSelf(SPELL_FRENZIED_ASSAULT, true);

        if ((activeDragonFlags & DRAGON_FLAG_STORM_RIDER) != 0)
            DoCastSelf(SPELL_SHADOW_WRAPPED, true);
    }

    void Reset() override
    {
        _Reset();
        _announcedWhelpBinding = false;
        _furiousRoarEnabled = false;
        _theOnlyEscapeState = NOT_STARTED;
        _furiousRoarCount = 0;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        instance->DoUpdateWorldState(WORLD_STATE_ID_THE_ONLY_ESCAPE, 0);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        if (Creature* protoBehemoth = instance->GetCreature(DATA_PROTO_BEHEMOTH))
            DoZoneInCombat(protoBehemoth);

        for (HalfusEncounterDragon const& dragonData : HalfusDragonData)
            if (Creature* dragon = instance->GetCreature(dragonData.DataType))
                if (dragon->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP))
                    dragon->UpdateEntry(dragonData.EncounterEntry);

        if ((instance->GetData(DATA_ACTIVE_DRAGON_FLAGS) & DRAGON_FLAG_EMERALD_WHELPS) != 0)
            if (GameObject* cage = instance->GetGameObject(DATA_WHELP_CAGE))
                cage->RemoveFlag(GO_FLAG_NOT_SELECTABLE);

        if (me->HasAura(SPELL_SHADOW_WRAPPED))
            events.ScheduleEvent(EVENT_SHADOW_NOVA, 7s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _DespawnAtEvade();
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (!caster)
            return;

        switch (spellInfo->Id)
        {
            case SPELL_BIND_WILL:
                // The whelps are announced once as a pack
                if (caster->GetEntry() != NPC_ORPHANED_EMERALD_WHELP)
                    Talk(SAY_ANNOUNCE_BIND_DRAGON, caster);
                else if (!_announcedWhelpBinding)
                {
                    Talk(SAY_ANNOUNCE_BIND_DRAGON, caster);
                    _announcedWhelpBinding = true;
                }
                break;
            case SPELL_DRAGONS_VENGEANCE:
                // The Only Escape: two dragons must die within 10 seconds of each other
                if (_theOnlyEscapeState == NOT_STARTED)
                {
                    _theOnlyEscapeState = IN_PROGRESS;
                    instance->DoUpdateWorldState(WORLD_STATE_ID_THE_ONLY_ESCAPE, 1);
                    events.ScheduleEvent(EVENT_RESET_ACHIEVEMENT, 10s);
                }
                else if (_theOnlyEscapeState == IN_PROGRESS)
                {
                    _theOnlyEscapeState = DONE;
                    instance->DoUpdateWorldState(WORLD_STATE_ID_THE_ONLY_ESCAPE, 2);
                    events.CancelEvent(EVENT_RESET_ACHIEVEMENT);
                }
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_furiousRoarEnabled && me->HealthBelowPctDamaged(50, damage))
        {
            _furiousRoarEnabled = true;
            events.ScheduleEvent(EVENT_FURIOUS_ROAR, 1ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING) || me->HasUnitState(UNIT_STATE_STUNNED))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHADOW_NOVA:
                    DoCastAOE(SPELL_SHADOW_NOVA);
                    events.Repeat(8s);
                    break;
                case EVENT_FURIOUS_ROAR:
                    // Three roars three seconds apart, then a 25 second break
                    if (_furiousRoarCount == 0)
                        Talk(SAY_ANNOUNCE_FURIOUS_ROAR);

                    DoCastAOE(SPELL_FURIOUS_ROAR);
                    if (_furiousRoarCount < 2)
                    {
                        ++_furiousRoarCount;
                        events.Repeat(3s);
                    }
                    else
                    {
                        _furiousRoarCount = 0;
                        events.Repeat(25s);
                    }
                    break;
                case EVENT_RESET_ACHIEVEMENT:
                    _theOnlyEscapeState = NOT_STARTED;
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool _announcedWhelpBinding;
    bool _furiousRoarEnabled;
    uint8 _theOnlyEscapeState;
    uint8 _furiousRoarCount;
};

// 44687 - Proto-Behemoth
struct npc_halfus_proto_behemoth : public PassiveAI
{
    npc_halfus_proto_behemoth(Creature* creature) : PassiveAI(creature), _instance(creature->GetInstanceScript()), _killedWhelps(0) { }

    void JustAppeared() override
    {
        if (!_instance)
            return;

        uint8 activeDragonFlags = uint8(_instance->GetData(DATA_ACTIVE_DRAGON_FLAGS));
        if ((activeDragonFlags & DRAGON_FLAG_EMERALD_WHELPS) != 0)
            DoCastSelf(SPELL_SUPERHEATED_BREATH, true);

        if ((activeDragonFlags & DRAGON_FLAG_TIME_WARDEN) != 0)
            DoCastSelf(SPELL_DANCING_FLAMES, true);
    }

    void Reset() override
    {
        _events.Reset();
        _killedWhelps = 0;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FIREBALL, 1s);

        if (me->HasAura(SPELL_DANCING_FLAMES))
        {
            _events.ScheduleEvent(EVENT_FIREBALL_BARRAGE, 13s);
            if (me->HasAura(SPELL_SUPERHEATED_BREATH))
                _events.ScheduleEvent(EVENT_SCORCHING_BREATH, 24s);
        }
        else if (me->HasAura(SPELL_SUPERHEATED_BREATH))
            _events.ScheduleEvent(EVENT_SCORCHING_BREATH, 13s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_ORPHANED_EMERALD_WHELP_KILLED)
            return;

        // The whelps count as one dragon once the whole pack is dead
        if (++_killedWhelps == OrphanedEmeraldWhelpPackSize)
            DoCastAOE(SPELL_DRAGONS_VENGEANCE, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FIREBALL:
                    if (!me->HasAura(SPELL_TIME_DILATION))
                    {
                        DoCastAOE(SPELL_FIREBALL, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                        _events.Repeat(2500ms);
                    }
                    else
                    {
                        DoCastAOE(SPELL_FIREBALL_SLOW, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                        _events.Repeat(3500ms);
                    }
                    break;
                case EVENT_FIREBALL_BARRAGE:
                    DoCastSelf(SPELL_FIREBALL_BARRAGE);
                    _events.Repeat(31s);
                    _events.RescheduleEvent(EVENT_FIREBALL, 11s);
                    break;
                case EVENT_SCORCHING_BREATH:
                    DoCastSelf(SPELL_SCORCHING_BREATH);
                    _events.Repeat(31s);
                    _events.RescheduleEvent(EVENT_FIREBALL, 11s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    uint8 _killedWhelps;
};

// 44645, 44652, 44650, 44797, 44641 - the chained dragons and the Orphaned Emerald Whelps
struct npc_halfus_enslaved_dragon : public ScriptedAI
{
    npc_halfus_enslaved_dragon(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();
        me->SetReactState(REACT_PASSIVE);
        if (IsUnresponsive())
            DoCastSelf(me->GetEntry() != NPC_ORPHANED_EMERALD_WHELP ? SPELL_UNRESPONSIVE_DRAGON : SPELL_UNRESPONSIVE_WHELP, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->SetDisableGravity(false);
        me->DespawnOrUnsummon(6s);

        if (!_instance)
            return;

        if (Creature* protoBehemoth = _instance->GetCreature(DATA_PROTO_BEHEMOTH))
        {
            if (me->GetOriginalEntry() != NPC_ORPHANED_EMERALD_WHELP)
                protoBehemoth->CastSpell(nullptr, SPELL_DRAGONS_VENGEANCE, true);
            else if (protoBehemoth->IsAIEnabled())
                protoBehemoth->AI()->DoAction(ACTION_ORPHANED_EMERALD_WHELP_KILLED);
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_DRAGON_FREED)
            return;

        if (me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            me->RemoveAllAuras();
            _events.ScheduleEvent(EVENT_LIFTOFF, 1ms);
        }
        else if (me->GetEntry() == NPC_ORPHANED_EMERALD_WHELP && me->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP))
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            _events.ScheduleEvent(EVENT_MOVE_OUT_OF_CAGE, 1ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_LIFTOFF:
                {
                    Position const pos(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 5.5f, me->GetOrientation());
                    me->SetDisableGravity(true);
                    me->SetHover(true);
                    me->GetMotionMaster()->MoveTakeoff(0, pos, {}, 4.0f);
                    _events.ScheduleEvent(EVENT_CAST_DEBUFF, 2500ms);
                    break;
                }
                case EVENT_MOVE_OUT_OF_CAGE:
                {
                    float angle = me->GetOrientation();
                    me->GetMotionMaster()->MovePoint(0, me->GetPositionX() + std::cos(angle) * 20.0f, me->GetPositionY() + std::sin(angle) * 20.0f, 888.1f);
                    _events.ScheduleEvent(EVENT_CAST_DEBUFF, 2500ms);
                    break;
                }
                case EVENT_CAST_DEBUFF:
                {
                    if (!_instance)
                        break;

                    Creature* halfus = _instance->GetCreature(BOSS_HALFUS_WYRMBREAKER);
                    Creature* protoBehemoth = _instance->GetCreature(DATA_PROTO_BEHEMOTH);
                    if (!halfus || !protoBehemoth)
                        break;

                    // Each freed dragon weakens Halfus or the Proto-Behemoth before it turns on the players
                    switch (me->GetEntry())
                    {
                        case NPC_NETHER_SCION_ENCOUNTER:
                            me->SetFacingToObject(halfus);
                            DoCastSelf(SPELL_NETHER_BLINDNESS);
                            break;
                        case NPC_SLATE_DRAGON_ENCOUNTER:
                            me->SetFacingToObject(halfus);
                            DoCastSelf(SPELL_STONE_TOUCH);
                            break;
                        case NPC_STORM_RIDER_ENCOUNTER:
                            me->SetFacingToObject(halfus);
                            DoCastSelf(SPELL_CYCLONE_WINDS);
                            break;
                        case NPC_TIME_WARDEN_ENCOUNTER:
                            me->SetFacingToObject(protoBehemoth);
                            DoCastSelf(SPELL_TIME_DILATION);
                            break;
                        case NPC_ORPHANED_EMERALD_WHELP:
                            me->SetFacingToObject(protoBehemoth);
                            DoCastSelf(SPELL_ATROPHIC_POISON);
                            break;
                        default:
                            break;
                    }
                    _events.ScheduleEvent(EVENT_BIND_TO_HALFUS_WILL, 2s);
                    break;
                }
                case EVENT_BIND_TO_HALFUS_WILL:
                    DoCastSelf(SPELL_BIND_WILL);
                    _events.ScheduleEvent(EVENT_ENGAGE_WITH_PLAYERS, 1s);
                    break;
                case EVENT_ENGAGE_WITH_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (!me->IsEngaged())
                        if (Unit* target = me->SelectNearestTarget(100.0f))
                            AttackStart(target);
                    break;
                default:
                    break;
            }
        }
    }

private:
    bool IsUnresponsive() const
    {
        if (!_instance)
            return false;

        uint8 activeDragonFlags = uint8(_instance->GetData(DATA_ACTIVE_DRAGON_FLAGS));
        switch (me->GetEntry())
        {
            case NPC_SLATE_DRAGON:
                return (activeDragonFlags & DRAGON_FLAG_SLATE_DRAGON) == 0;
            case NPC_NETHER_SCION:
                return (activeDragonFlags & DRAGON_FLAG_NETHER_SCION) == 0;
            case NPC_STORM_RIDER:
                return (activeDragonFlags & DRAGON_FLAG_STORM_RIDER) == 0;
            case NPC_TIME_WARDEN:
                return (activeDragonFlags & DRAGON_FLAG_TIME_WARDEN) == 0;
            case NPC_ORPHANED_EMERALD_WHELP:
                return (activeDragonFlags & DRAGON_FLAG_EMERALD_WHELPS) == 0;
            default:
                return false;
        }
    }

    EventMap _events;
    InstanceScript* _instance;
};

// 205087 - Whelp Cage
struct go_halfus_whelp_cage : public GameObjectAI
{
    go_halfus_whelp_cage(GameObject* go) : GameObjectAI(go) { }

    bool OnReportUse(Player* /*player*/) override
    {
        if (me->HasFlag(GO_FLAG_NOT_SELECTABLE))
            return true;

        me->SetFlag(GO_FLAG_NOT_SELECTABLE);

        // No event is linked to opening the cage, so the whelps inside are looked up directly
        std::vector<Creature*> whelps;
        me->GetCreatureListWithEntryInGrid(whelps, NPC_ORPHANED_EMERALD_WHELP, 20.0f);
        for (Creature* whelp : whelps)
            if (whelp->IsAIEnabled())
                whelp->AI()->DoAction(ACTION_DRAGON_FREED);

        return true;
    }
};

// 84246 - Bind Will
class spell_halfus_bind_will : public SpellScript
{
    void HandleHit(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_halfus_bind_will::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 83862, 86058 - Fireball
class spell_halfus_fireball : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIREBALL_BARRAGE_FAST, SPELL_FIREBALL_BARRAGE_SLOW });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), GetSpellInfo()->Id == SPELL_FIREBALL_SLOW ? SPELL_FIREBALL_BARRAGE_SLOW : SPELL_FIREBALL_BARRAGE_FAST, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_halfus_fireball::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 83719 - Fireball Barrage
class spell_halfus_fireball_barrage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIREBALL_BARRAGE_FAST, SPELL_FIREBALL_BARRAGE_SLOW, SPELL_TIME_DILATION });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), caster->HasAura(SPELL_TIME_DILATION) ? SPELL_FIREBALL_BARRAGE_SLOW : SPELL_FIREBALL_BARRAGE_FAST, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_halfus_fireball_barrage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_halfus_fireball_barrage::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 83603 - Stone Touch
class spell_halfus_stone_touch : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PARALYSIS });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_PARALYSIS, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_halfus_stone_touch::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 83962 - Dancing Flames
class spell_halfus_dancing_flames : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The cosmetic flames land on the Proto-Behemoth's distant flight path, never next to the stalker
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target)
        {
            float dist = target->GetDistance2d(caster);
            return dist <= 40.0f || dist >= 100.0f;
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_halfus_dancing_flames::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 86003, 86022 - Unresponsive
class spell_halfus_unresponsive : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Creature* target = GetHitCreature())
            target->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_halfus_unresponsive::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_halfus_wyrmbreaker()
{
    RegisterBastionOfTwilightCreatureAI(boss_halfus_wyrmbreaker);
    RegisterBastionOfTwilightCreatureAI(npc_halfus_proto_behemoth);
    RegisterBastionOfTwilightCreatureAI(npc_halfus_enslaved_dragon);
    RegisterBastionOfTwilightGameObjectAI(go_halfus_whelp_cage);
    RegisterSpellScript(spell_halfus_bind_will);
    RegisterSpellScript(spell_halfus_fireball);
    RegisterSpellScript(spell_halfus_fireball_barrage);
    RegisterSpellScript(spell_halfus_stone_touch);
    RegisterSpellScript(spell_halfus_dancing_flames);
    RegisterSpellScript(spell_halfus_unresponsive);
}
