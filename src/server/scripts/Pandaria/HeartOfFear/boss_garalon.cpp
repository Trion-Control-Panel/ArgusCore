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
#include "heart_of_fear.h"
#include "Creature.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "Vehicle.h"
#include <array>
#include <deque>

enum GaralonSpells
{
    // Garalon
    SPELL_FURIOUS_SWIPE         = 122735,   // Cone; fewer than 2 targets hit -> Fury
    SPELL_FURY                  = 122754,
    SPELL_CRUSH_BODY_VIS        = 122082,   // Periodic, triggers SPELL_CRUSH_TRIGGER every second
    SPELL_CRUSH_TRIGGER         = 117709,   // Dummy on enemies underneath the body
    SPELL_CRUSH                 = 122774,
    SPELL_MASSIVE_CRUSH         = 128555,   // Hard enrage
    SPELL_PHER_INIT_CAST        = 123808,   // 2 s cast, force casts SPELL_PHEROMONES_AURA on the nearest player
    SPELL_PHEROMONES_AURA       = 122835,   // Periodic: taunt, Pungency, damage + trail, pass to allies
    SPELL_PHEROMONES_TAUNT      = 123109,
    SPELL_PUNGENCY              = 123081,
    SPELL_PHEROMONES_SWITCH     = 123100,
    SPELL_PHER_CANT_BE_HIT      = 124056,   // 5 s marker applied with SPELL_PHEROMONES_AURA
    SPELL_PHEROMONES_DUMMY      = 130662,
    SPELL_DAMAGED               = 123818,   // Heroic, 33%
    SPELL_BROKEN_LEG            = 122786,   // Stacking slow on Garalon
    SPELL_MEND_LEG              = 123495,
    SPELL_GARALON_BONUS         = 132196,

    // Pheromone Trail
    SPELL_PHER_TRAIL_DMG_A      = 123106,   // Triggers SPELL_PHER_TRAIL_DMG every second

    // Garalon's Leg
    SPELL_WEAK_POINTS_FR        = 122757,   // Normally applied by Ride Vehicle (Front Right Leg) 123430
    SPELL_WEAK_POINTS_FL        = 123424,   // Ride Vehicle (Front Left Leg) 123431
    SPELL_WEAK_POINTS_BL        = 123425,   // Ride Vehicle (Back Left Leg) 123432
    SPELL_WEAK_POINTS_BR        = 123427,   // Ride Vehicle (Back Right Leg) 123433
    SPELL_BROKEN_LEG_VIS        = 123500
};

enum GaralonEvents
{
    EVENT_FURIOUS_SWIPE         = 1,
    EVENT_PHEROMONES,
    EVENT_PHEROMONES_CHECK,
    EVENT_CRUSH,                // First crush, then periodic in Heroic
    EVENT_CRUSH_REACTIVE,       // Players underneath / Pheromones passed (Normal)
    EVENT_MEND_LEG,
    EVENT_GARALON_BERSERK
};

enum GaralonActions
{
    ACTION_FUR_SWIPE_FAILED     = 101,
    ACTION_PLAYERS_UNDERNEATH,
    ACTION_PHEROMONES_JUMP,
    ACTION_LEG_IS_DEAD,         // SetGUID id: leg broken
    ACTION_MEND_LEG,            // Leg: heal and restore
    ACTION_LEG_UPDATE_STATE     // Leg: re-read Garalon's activation state
};

enum GaralonData
{
    DATA_GARALON_ACTIVE         = 201,  // Garalon GetData: trash cleared, fight can start
    DATA_LEG_TO_MEND            = 202,  // Garalon GetGUID: leg targeted by the current Mend Leg
    DATA_LEG_SEAT               = 203   // Leg SetData: seat taken on Garalon
};

enum GaralonCreatures
{
    NPC_GARALON_LEG             = 63053,
    NPC_PHEROMONE_TRAIL         = 63021
};

constexpr uint32 DISPLAY_LEG_ACTIVE = 42852;
constexpr uint8 GARALON_LEG_COUNT = 4;

// Weak Points aura per seat, in the order of the four Ride Vehicle leg spells
constexpr std::array<uint32, GARALON_LEG_COUNT> GaralonWeakPoints = { SPELL_WEAK_POINTS_FR, SPELL_WEAK_POINTS_FL, SPELL_WEAK_POINTS_BL, SPELL_WEAK_POINTS_BR };

// 62164 - Garalon
struct boss_garalon : public BossAI
{
    boss_garalon(Creature* creature) : BossAI(creature, DATA_GARALON), _active(false), _damaged(false), _crushPending(false),
        _activationTimer(5000) { }

    void Reset() override
    {
        _Reset();

        _damaged = false;
        _crushPending = false;
        _brokenLegs.clear();
        _legToMend.Clear();

        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_PHEROMONES_TAUNT, false);
        me->SetCanMelee(false); // He only melees while Damaged
        ApplyActivationState();
        RefreshLegs();
    }

    void JustSummoned(Creature* summon) override
    {
        // The legs are vehicle accessories: they must not end up in the summon list (DespawnAll on reset)
        if (summon->GetEntry() == NPC_GARALON_LEG)
            return;

        BossAI::JustSummoned(summon);
    }

    void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
    {
        if (!apply || passenger->GetEntry() != NPC_GARALON_LEG || seatId < 0 || seatId >= GARALON_LEG_COUNT)
            return;

        if (Creature* leg = passenger->ToCreature())
            if (leg->IsAIEnabled())
                leg->AI()->SetData(DATA_LEG_SEAT, uint32(seatId));
    }

    void JustEngagedWith(Unit* who) override
    {
        if (!_active)
        {
            EnterEvadeMode(EvadeReason::Other);
            return;
        }

        BossAI::_JustEngagedWith(who);
        if (instance->GetBossState(DATA_GARALON) != IN_PROGRESS)
            return; // Sequence break: _JustEngagedWith already evaded

        SetWallsState(GO_STATE_READY);
        DoCastSelf(SPELL_CRUSH_BODY_VIS, true);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        ForEachLeg([this](Creature* leg)
        {
            if (leg->IsAlive() && !leg->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
                instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, leg);
        });

        events.ScheduleEvent(EVENT_FURIOUS_SWIPE, 8s, 11s);
        events.ScheduleEvent(EVENT_PHEROMONES, 2s, 3s);
        events.ScheduleEvent(EVENT_PHEROMONES_CHECK, 10s);
        events.ScheduleEvent(EVENT_CRUSH, 30s);
        events.ScheduleEvent(EVENT_GARALON_BERSERK, 7min);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        CleanupEncounter();
        ForEachLeg([why](Creature* leg)
        {
            if (leg->IsAIEnabled())
                leg->AI()->EnterEvadeMode(why);
        });

        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        CleanupEncounter();

        // Path to Mel'jarak (not used in LFR)
        if (!IsLFR())
        {
            std::list<GameObject*> doors;
            me->GetGameObjectListWithEntryInGrid(doors, GOB_DOOR_TO_MELJARAK, 100.0f);
            for (GameObject* door : doors)
                door->SetGoState(GO_STATE_ACTIVE);
        }

        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            me->CastSpell(player, SPELL_GARALON_BONUS, true);
        });
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_GARALON_VISIBLE:
                if (!_active && CheckTrash())
                {
                    _active = true;
                    ApplyActivationState();
                    RefreshLegs();
                }
                break;
            case ACTION_FUR_SWIPE_FAILED:
                me->AddAura(SPELL_FURY, me);
                break;
            case ACTION_PHEROMONES_JUMP:
                // Normal difficulty only: Garalon also crushes when Pheromones pass to a new target
                if (IsHeroic() || IsLFR())
                    break;
                [[fallthrough]];
            case ACTION_PLAYERS_UNDERNEATH:
                if (me->IsEngaged() && !_crushPending)
                {
                    _crushPending = true;
                    events.ScheduleEvent(EVENT_CRUSH_REACTIVE, 3s);
                }
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_GARALON_ACTIVE)
            return _active ? 1 : 0;

        return 0;
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_LEG_TO_MEND)
            return _legToMend;

        return ObjectGuid::Empty;
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != ACTION_LEG_IS_DEAD || !me->IsEngaged())
            return;

        if (std::find(_brokenLegs.begin(), _brokenLegs.end(), guid) != _brokenLegs.end())
            return;

        _brokenLegs.push_back(guid);
        events.ScheduleEvent(EVENT_MEND_LEG, 30s);

        // Broken Leg: stacking slow, and 3% of Garalon's maximum health
        me->AddAura(SPELL_BROKEN_LEG, me);
        Unit::DealDamage(me, me, uint32(me->CountPctFromMaxHealth(3)));
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            // Garalon stays inert until the Set'thik trash of his terrace is dead
            if (!_active && !me->IsInEvadeMode())
            {
                if (_activationTimer <= diff)
                {
                    _activationTimer = 2000;
                    DoAction(ACTION_GARALON_VISIBLE);
                }
                else
                    _activationTimer -= diff;
            }
            return;
        }

        if (!_damaged && IsHeroic() && me->HealthBelowPct(34))
        {
            _damaged = true;
            DoCastSelf(SPELL_DAMAGED, true);
            me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_PHEROMONES_TAUNT, true); // Ignores Pheromones from now on
            me->SetCanMelee(true);
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FURIOUS_SWIPE:
                    DoCastSelf(SPELL_FURIOUS_SWIPE);
                    events.Repeat(8s);
                    break;
                case EVENT_PHEROMONES:
                    DoCastSelf(SPELL_PHER_INIT_CAST);
                    break;
                case EVENT_PHEROMONES_CHECK:
                    // Pheromones are lost when their carrier dies: put them on the nearest player again
                    if (!AnyPlayerHasPheromones())
                        DoCastSelf(SPELL_PHER_INIT_CAST);
                    events.Repeat(5s);
                    break;
                case EVENT_CRUSH:
                    DoCastSelf(SPELL_CRUSH);
                    if (IsHeroic()) // In Heroic difficulty Garalon periodically crushes foes
                        events.Repeat(37500ms);
                    break;
                case EVENT_CRUSH_REACTIVE:
                    DoCastSelf(SPELL_CRUSH);
                    _crushPending = false;
                    break;
                case EVENT_MEND_LEG:
                    MendNextLeg();
                    break;
                case EVENT_GARALON_BERSERK:
                    DoCastSelf(SPELL_HOF_BERSERK, true);
                    DoCastSelf(SPELL_MASSIVE_CRUSH);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // True when the trash in front of Garalon is dead
    bool CheckTrash() const
    {
        return !me->FindNearestCreature(NPC_SETTHIK_GUSTWING, 100.0f) && !me->FindNearestCreature(NPC_SETTHIK_ZEPHYRIAN, 100.0f);
    }

    void ApplyActivationState()
    {
        if (_active)
        {
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetUninteractible(false);
            me->SetReactState(REACT_DEFENSIVE);
        }
        else
        {
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetUninteractible(true);
            me->SetReactState(REACT_PASSIVE);
        }
    }

    template <typename F>
    void ForEachLeg(F&& func)
    {
        Vehicle* kit = me->GetVehicleKit();
        if (!kit)
            return;

        for (int8 seat = 0; seat < GARALON_LEG_COUNT; ++seat)
            if (Unit* passenger = kit->GetPassenger(seat))
                if (Creature* leg = passenger->ToCreature())
                    if (leg->GetEntry() == NPC_GARALON_LEG)
                        func(leg);
    }

    // Legs: full health, Weak Points restored, attackable state follows Garalon's
    void RefreshLegs()
    {
        ForEachLeg([](Creature* leg)
        {
            if (leg->IsAIEnabled())
                leg->AI()->DoAction(ACTION_LEG_UPDATE_STATE);
        });
    }

    void SetWallsState(GOState state)
    {
        std::list<GameObject*> walls;
        me->GetGameObjectListWithEntryInGrid(walls, GOB_GARALON_WALLS, 100.0f);
        for (GameObject* wall : walls)
            wall->SetGoState(state);
    }

    bool AnyPlayerHasPheromones() const
    {
        bool found = false;
        me->GetMap()->DoOnPlayers([&found](Player* player)
        {
            if (player->IsAlive() && player->HasAura(SPELL_PHEROMONES_AURA))
                found = true;
        });
        return found;
    }

    void MendNextLeg()
    {
        while (!_brokenLegs.empty())
        {
            ObjectGuid legGuid = _brokenLegs.front();
            _brokenLegs.pop_front();

            Creature* leg = ObjectAccessor::GetCreature(*me, legGuid);
            if (!leg || !leg->IsAlive() || !leg->IsAIEnabled())
                continue;

            _legToMend = legGuid;
            DoCastSelf(SPELL_MEND_LEG, true);
            _legToMend.Clear();

            leg->AI()->DoAction(ACTION_MEND_LEG);
            if (Aura* brokenLeg = me->GetAura(SPELL_BROKEN_LEG))
                brokenLeg->ModStackAmount(-1);
            return;
        }
    }

    void CleanupEncounter()
    {
        SetWallsState(GO_STATE_ACTIVE);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ForEachLeg([this](Creature* leg)
        {
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, leg);
        });

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PHEROMONES_AURA);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PHEROMONES_DUMMY);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PUNGENCY);

        // The trails are summoned by the Pheromones carrier, not by Garalon
        std::list<Creature*> trails;
        me->GetCreatureListWithEntryInGrid(trails, NPC_PHEROMONE_TRAIL, 500.0f);
        for (Creature* trail : trails)
            trail->DespawnOrUnsummon();
    }

    bool _active;
    bool _damaged;
    bool _crushPending;
    uint32 _activationTimer;
    std::deque<ObjectGuid> _brokenLegs;
    ObjectGuid _legToMend;
};

// 63053 - Garalon's Leg
struct npc_garalon_leg : public ScriptedAI
{
    npc_garalon_leg(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _seat(-1), _broken(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisplayId(DISPLAY_LEG_ACTIVE);
        Mend(false);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != DATA_LEG_SEAT || value >= GARALON_LEG_COUNT)
            return;

        _seat = int8(value);
        ApplyWeakPoints();
        UpdateAttackableState();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_MEND_LEG:
                Mend(true);
                break;
            case ACTION_LEG_UPDATE_STATE:
                Mend(false);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_broken)
        {
            damage = 0;
            return;
        }

        // The legs never die: at 0 health they break, until Garalon mends them
        if (damage >= me->GetHealth())
        {
            damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;
            Break();
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        // Attacking a leg pulls Garalon
        if (Creature* garalon = GetGaralon())
            if (garalon->IsAlive() && !garalon->IsEngaged() && IsGaralonActive(garalon))
                garalon->EngageWithTarget(who);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    Creature* GetGaralon() const
    {
        return _instance ? _instance->GetCreature(DATA_GARALON) : nullptr;
    }

    static bool IsGaralonActive(Creature* garalon)
    {
        return garalon && garalon->IsAIEnabled() && garalon->AI()->GetData(DATA_GARALON_ACTIVE) != 0;
    }

    void UpdateAttackableState()
    {
        if (!_broken && IsGaralonActive(GetGaralon()))
        {
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetUninteractible(false);
        }
        else
        {
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetUninteractible(true);
        }
    }

    void ApplyWeakPoints()
    {
        for (uint32 spellId : GaralonWeakPoints)
            me->RemoveAurasDueToSpell(spellId);

        if (!_broken && _seat >= 0 && _seat < GARALON_LEG_COUNT)
            DoCastSelf(GaralonWeakPoints[_seat], true);
    }

    void Mend(bool sendFrame)
    {
        _broken = false;
        me->RemoveAurasDueToSpell(SPELL_BROKEN_LEG_VIS);
        me->SetFullHealth();
        ApplyWeakPoints();
        UpdateAttackableState();

        if (sendFrame && _instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void Break()
    {
        _broken = true;
        ApplyWeakPoints();
        me->AddAura(SPELL_BROKEN_LEG_VIS, me);
        UpdateAttackableState();

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (Creature* garalon = GetGaralon())
            if (garalon->IsAIEnabled())
                garalon->AI()->SetGUID(me->GetGUID(), ACTION_LEG_IS_DEAD);
    }

    InstanceScript* _instance;
    int8 _seat;
    bool _broken;
};

// 63021 - Pheromone Trail
struct npc_pheromone_trail : public ScriptedAI
{
    npc_pheromone_trail(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_PHER_TRAIL_DMG_A, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 122735 - Furious Swipe
class spell_garalon_furious_swipe : public SpellScript
{
    void CheckTargetCount(std::list<WorldObject*>& targets)
    {
        if (targets.size() >= 2)
            return;

        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_FUR_SWIPE_FAILED);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_furious_swipe::CheckTargetCount, EFFECT_0,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};

// 123808 - Pheromones (initial force cast)
class spell_garalon_pheromones_forcecast : public SpellScript
{
    void SelectTarget(std::list<WorldObject*>& targets)
    {
        targets.clear();
        if (Player* target = GetCaster()->SelectNearestPlayer(100.0f))
            targets.push_back(target);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_pheromones_forcecast::SelectTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 123495 - Mend Leg
class spell_garalon_mend_leg : public SpellScript
{
    void SelectTarget(std::list<WorldObject*>& targets)
    {
        targets.clear();

        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        if (Creature* leg = ObjectAccessor::GetCreature(*caster, caster->AI()->GetGUID(DATA_LEG_TO_MEND)))
            targets.push_back(leg);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_mend_leg::SelectTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 117709 - Crush Trigger
class spell_garalon_crush_trigger : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // Something is standing underneath Garalon's body
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_PLAYERS_UNDERNEATH);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_garalon_crush_trigger::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 123109 - Pheromones (taunt)
class spell_garalon_pheromones_taunt : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            return target->GetEntry() != NPC_GARALON;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_pheromones_taunt::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_pheromones_taunt::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 128573 - Pheromones (summon Pheromone Trail)
class spell_garalon_pheromones_summon : public SpellScript
{
    SpellCastResult CheckCast()
    {
        // No new trail on top of an existing one
        std::list<Creature*> trails;
        GetCaster()->GetCreatureListWithEntryInGrid(trails, NPC_PHEROMONE_TRAIL, 4.0f);
        if (!trails.empty())
            return SPELL_FAILED_DONT_REPORT;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_garalon_pheromones_summon::CheckCast);
    }
};

// 123120 - Pheromone Trail (damage)
class spell_garalon_pheromones_trail_dmg : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Entry-type area target without conditions: keep players only (not Garalon, his legs or the trails)
        targets.remove_if([](WorldObject* target)
        {
            return target->GetTypeId() != TYPEID_PLAYER;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_pheromones_trail_dmg::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 123100 - Pheromones (pass to a nearby ally)
class spell_garalon_pheromones_switch : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            Player* player = target->ToPlayer();
            // Not back to the carrier, and not to someone who just carried them
            return !player || player == caster || player->HasAura(SPELL_PHEROMONES_AURA) || player->HasAura(SPELL_PHER_CANT_BE_HIT);
        });

        if (targets.size() > 1)
        {
            targets.sort(Trinity::ObjectDistanceOrderPred(caster));
            targets.resize(1);
        }
    }

    void HandleForceCast(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_PHEROMONES_AURA);

        if (InstanceScript* instance = caster->GetInstanceScript())
            if (Creature* garalon = instance->GetCreature(DATA_GARALON))
                if (garalon->IsAIEnabled())
                    garalon->AI()->DoAction(ACTION_PHEROMONES_JUMP);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garalon_pheromones_switch::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_garalon_pheromones_switch::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

void AddSC_boss_garalon()
{
    RegisterHeartOfFearCreatureAI(boss_garalon);
    RegisterHeartOfFearCreatureAI(npc_garalon_leg);
    RegisterHeartOfFearCreatureAI(npc_pheromone_trail);
    RegisterSpellScript(spell_garalon_furious_swipe);
    RegisterSpellScript(spell_garalon_pheromones_forcecast);
    RegisterSpellScript(spell_garalon_mend_leg);
    RegisterSpellScript(spell_garalon_crush_trigger);
    RegisterSpellScript(spell_garalon_pheromones_taunt);
    RegisterSpellScript(spell_garalon_pheromones_summon);
    RegisterSpellScript(spell_garalon_pheromones_trail_dmg);
    RegisterSpellScript(spell_garalon_pheromones_switch);
}
