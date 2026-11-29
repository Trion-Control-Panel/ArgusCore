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
#include "boss_lord_rhyolith.h"
#include "Containers.h"
#include "firelands.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Vehicle.h"

enum RhyolithTexts
{
    SAY_ENGAGE                  = 0,
    SAY_CONCUSSIVE_STOMP        = 1,
    SAY_ANNOUNCE_DRINK_MAGMA    = 2,
    SAY_HEATED_VOLCANO          = 3,
    SAY_ANNOUNCE_ARMOR_WEAKENED = 4,
    SAY_ARMOR_WEAKENED          = 5,
    SAY_SLAY                    = 9
};

enum RhyolithSpells
{
    // Lord Rhyolith
    SPELL_OBSIDIAN_ARMOR                    = 98632,
    SPELL_CONCUSSIVE_STOMP                  = 97282,
    SPELL_VOLCANIC_BIRTH                    = 98010,
    SPELL_HEATED_VOLCANO                    = 98493,
    SPELL_DRINK_MAGMA                       = 98034,
    SPELL_SUPERHEATED                       = 101304,
    SPELL_MOLTEN_SPEW                       = 98043,
    SPELL_SUMMON_FRAGMENT_OF_RHYOLITH       = 98135,
    SPELL_SUMMON_SPARK_OF_RHYOLITH          = 98553,
    SPELL_IMMOLATION                        = 99846,
    SPELL_BURNING_FEET                      = 98837,
    SPELL_BALANCE_BAR                       = 98226,
    SPELL_MOLTEN_ARMOR                      = 98255,

    // Volcano
    SPELL_EXPLOSION                         = 97719,
    SPELL_VOLCANO_SMOKE                     = 97699,
    SPELL_ERUPTION                          = 98264,
    SPELL_LAVA_STRIKE                       = 98491,
    SPELL_ERUPTION_DAMAGE                   = 98492,

    // Crater
    SPELL_MAGMA_FLOW                        = 97225,
    SPELL_MAGMA_FLOW_AREA                   = 97230,
    SPELL_MAGMA                             = 98472,
    SPELL_LAVA_TUBE                         = 98265,

    // Spark of Rhyolith
    SPELL_IMMOLATION_SPARK                  = 98597,
    SPELL_INFERNAL_RAGE                     = 98596,

    // Fragment of Rhyolith
    SPELL_MELTDOWN                          = 98646,

    // Liquid Obsidian
    SPELL_FUSE                              = 99875
};

enum RhyolithCreatures
{
    NPC_SPARK_OF_RHYOLITH       = 53211,
    NPC_FRAGMENT_OF_RHYOLITH    = 52620,
    NPC_CRATER                  = 52866,
    NPC_LIQUID_OBSIDIAN         = 52619,
    NPC_VOLCANO                 = 52582,
    NPC_LEFT_FOOT               = 52577,
    NPC_RIGHT_FOOT              = 53087,
    NPC_RHYOLITH_PHASE_TWO      = 53772,
    NPC_MOVEMENT_CONTROLLER     = 52659
};

enum RhyolithEvents
{
    EVENT_CHECK_MOVE            = 1,
    EVENT_CONCUSSIVE_STOMP,
    EVENT_HEATED_VOLCANO,
    EVENT_CHECK_RHYOLITH,
    EVENT_MAGMA_FLOW,
    EVENT_MAGMA_FLOW_START,
    EVENT_MAGMA_FLOW_END,
    EVENT_START_MOVE,
    EVENT_INFERNAL_RAGE,
    EVENT_SUPERHEATED,
    EVENT_FRAGMENT,
    EVENT_SPARK,
    EVENT_ERUPTION
};

enum RhyolithMisc
{
    DATA_HITS                       = 1,
    DATA_AMBI_TURNER                = 2,
    DATA_HEATED                     = 3,
    ACTION_ADD_MOLTEN_ARMOR         = 1,
    ACTION_REMOVE_MOLTEN_ARMOR      = 2,
    ACTION_ADD_OBSIDIAN_ARMOR       = 3,
    ACTION_REMOVE_OBSIDIAN_ARMOR    = 4,
    ACTION_PHASE_TWO_DIED           = 5,

    OBSIDIAN_ARMOR_STACKS           = 80,
    OBSIDIAN_ARMOR_VOLCANO_STACKS   = 16,
    BALANCE_CENTER                  = 25,
    BALANCE_MAX                     = 50
};

// 52558 - Lord Rhyolith
struct boss_lord_rhyolith : public BossAI
{
    boss_lord_rhyolith(Creature* creature) : BossAI(creature, DATA_LORD_RHYOLITH), _curMove(0), _achievementFailed(false), _phaseTwo(false)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
        me->SetSpeedRate(MOVE_RUN, 0.3f);
        me->SetSpeedRate(MOVE_WALK, 0.3f);
        me->SetFullHealth();
        me->SetReactState(REACT_PASSIVE);
        me->LowerPlayerDamageReq(me->GetMaxHealth());
        me->SetVisible(true);

        _curMove = 0;
        _achievementFailed = false;
        _phaseTwo = false;
        _controllerGUID.Clear();

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BALANCE_BAR);
        instance->SetData(DATA_RHYOLITH_HEALTH_SHARED, me->GetMaxHealth() / 2);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BALANCE_BAR);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Only his legs can be damaged; the health of both is shared and mirrored on him
        damage = 0;
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_RHYOLITH_PHASE_TWO)
            return;

        BossAI::JustSummoned(summon);
        if (summon->GetEntry() == NPC_LIQUID_OBSIDIAN)
            summon->SetReactState(REACT_PASSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_ENGAGE);

        _curMove = 0;
        _achievementFailed = false;
        _phaseTwo = false;

        if (Creature* controller = me->SummonCreature(NPC_MOVEMENT_CONTROLLER, RhyolithMovePos[_curMove]))
        {
            // The reference never stored the controller, which left him walking straight to the edge whatever the raid did
            _controllerGUID = controller->GetGUID();
            me->SetWalk(true);
            me->GetMotionMaster()->MoveFollow(controller, 0.0f, 0.0f);
        }

        instance->SetData(DATA_RHYOLITH_HEALTH_SHARED, me->GetMaxHealth() / 2);
        DoCastAOE(SPELL_BALANCE_BAR, true);

        events.ScheduleEvent(EVENT_CHECK_MOVE, 1s);
        events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP, 10s);
        events.ScheduleEvent(EVENT_HEATED_VOLCANO, 25s, 30s);
        events.ScheduleEvent(EVENT_FRAGMENT, 25s, 30s);
        events.ScheduleEvent(EVENT_SUPERHEATED, IsHeroic() ? 5min : 6min);
    }

    void JustReachedHome() override
    {
        _JustReachedHome();
        if (Vehicle* vehicle = me->GetVehicleKit())
            vehicle->InstallAllAccessories(false);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BALANCE_BAR);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BALANCE_BAR);
        CastFirelandsSmouldering(me);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == ACTION_PHASE_TWO_DIED)
            _phaseTwoKillerGUID = guid;
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_AMBI_TURNER)
            return _achievementFailed ? 0 : 1;
        return 0;
    }

    void DoAction(int32 action) override
    {
        Creature* leftFoot = GetFoot(NPC_LEFT_FOOT);
        Creature* rightFoot = GetFoot(NPC_RIGHT_FOOT);

        switch (action)
        {
            case ACTION_ADD_MOLTEN_ARMOR:
                DoCastSelf(SPELL_MOLTEN_ARMOR, true);
                for (Creature* foot : { leftFoot, rightFoot })
                    if (foot)
                        foot->CastSpell(foot, SPELL_MOLTEN_ARMOR, true);
                break;
            case ACTION_REMOVE_MOLTEN_ARMOR:
                me->RemoveAuraFromStack(SPELL_MOLTEN_ARMOR);
                for (Creature* foot : { leftFoot, rightFoot })
                    if (foot)
                        foot->RemoveAuraFromStack(SPELL_MOLTEN_ARMOR);
                break;
            case ACTION_ADD_OBSIDIAN_ARMOR:
                for (Creature* foot : { leftFoot, rightFoot })
                    if (foot)
                        foot->CastSpell(foot, SPELL_OBSIDIAN_ARMOR, true);
                break;
            case ACTION_REMOVE_OBSIDIAN_ARMOR:
                // An active volcano melts away a good part of the armor
                Talk(SAY_ANNOUNCE_ARMOR_WEAKENED);
                Talk(SAY_ARMOR_WEAKENED);
                for (Creature* foot : { leftFoot, rightFoot })
                    if (foot)
                        if (Aura* armor = foot->GetAura(SPELL_OBSIDIAN_ARMOR))
                            armor->ModStackAmount(-OBSIDIAN_ARMOR_VOLCANO_STACKS);
                break;
            case ACTION_PHASE_TWO_DIED:
                // The loot and the kill credit are on him: whoever killed the second phase kills him
                me->SetVisible(true);
                if (Unit* killer = ObjectAccessor::GetUnit(*me, _phaseTwoKillerGUID))
                    Unit::Kill(killer, me);
                else
                    me->KillSelf();
                break;
            default:
                break;
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_phaseTwo)
            return;

        if (uint32 sharedHealth = instance->GetData(DATA_RHYOLITH_HEALTH_SHARED))
            me->SetHealth(std::min<uint64>(uint64(sharedHealth) * 2, me->GetMaxHealth()));

        if (me->HealthBelowPct(25))
        {
            EnterPhaseTwo();
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_MOVE:
                    UpdateSteering();
                    events.Repeat(1s);
                    break;
                case EVENT_CONCUSSIVE_STOMP:
                    Talk(SAY_CONCUSSIVE_STOMP);
                    DoCastAOE(SPELL_CONCUSSIVE_STOMP);
                    events.Repeat(35s, 40s);
                    break;
                case EVENT_HEATED_VOLCANO:
                {
                    // Prefer a dormant volcano in front of him
                    std::list<Creature*> volcanos;
                    me->GetCreatureListWithEntryInGrid(volcanos, NPC_VOLCANO, 300.0f);
                    volcanos.remove_if([](Creature* volcano) { return volcano->HasAura(SPELL_ERUPTION); });

                    if (!volcanos.empty())
                    {
                        std::list<Creature*> ahead;
                        for (Creature* volcano : volcanos)
                            if (me->HasInArc(float(M_PI) / 2, volcano))
                                ahead.push_back(volcano);

                        Creature* target = Trinity::Containers::SelectRandomContainerElement(ahead.empty() ? volcanos : ahead);
                        Talk(SAY_HEATED_VOLCANO);
                        DoCast(target, SPELL_HEATED_VOLCANO, true);
                    }
                    events.Repeat(45s, 50s);
                    break;
                }
                case EVENT_SPARK:
                    me->CastSpell(RhyolithVolcanoPos[urand(0, RHYOLITH_MAX_VOLCANO - 1)], SPELL_SUMMON_SPARK_OF_RHYOLITH, true);
                    events.ScheduleEvent(EVENT_FRAGMENT, 30s);
                    break;
                case EVENT_FRAGMENT:
                {
                    std::vector<uint32> spots(RHYOLITH_MAX_VOLCANO);
                    for (uint32 i = 0; i < RHYOLITH_MAX_VOLCANO; ++i)
                        spots[i] = i;
                    Trinity::Containers::RandomResize(spots, 5);
                    for (uint32 spot : spots)
                        me->CastSpell(RhyolithVolcanoPos[spot], SPELL_SUMMON_FRAGMENT_OF_RHYOLITH, true);
                    events.ScheduleEvent(EVENT_SPARK, 30s);
                    break;
                }
                case EVENT_SUPERHEATED:
                    DoCastSelf(SPELL_SUPERHEATED, true);
                    events.Repeat(10s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    Creature* GetFoot(uint32 entry) const
    {
        if (Vehicle* vehicle = me->GetVehicleKit())
            for (int8 seat = 0; seat < 2; ++seat)
                if (Unit* passenger = vehicle->GetPassenger(seat))
                    if (passenger->GetEntry() == entry)
                        return passenger->ToCreature();

        return me->FindNearestCreature(entry, 100.0f);
    }

    void SetBurningFeet(bool apply)
    {
        for (uint32 entry : { NPC_LEFT_FOOT, NPC_RIGHT_FOOT })
        {
            if (Creature* foot = GetFoot(entry))
            {
                if (apply)
                    foot->CastSpell(foot, SPELL_BURNING_FEET, true);
                else
                    foot->RemoveAurasDueToSpell(SPELL_BURNING_FEET);
            }
        }
    }

    // The leg that takes more damage in the last seconds steers him; with the legs damaged equally he walks on
    void UpdateSteering()
    {
        Creature* controller = ObjectAccessor::GetCreature(*me, _controllerGUID);
        Creature* leftFoot = GetFoot(NPC_LEFT_FOOT);
        Creature* rightFoot = GetFoot(NPC_RIGHT_FOOT);
        if (!controller || !leftFoot || !rightFoot)
            return;

        // He reached the lava at the edge of the plateau and drinks from it
        if (me->GetDistance2d(controller) <= 2.0f)
        {
            me->StopMoving();
            Talk(SAY_ANNOUNCE_DRINK_MAGMA);
            DoCastSelf(SPELL_DRINK_MAGMA);
            events.DelayEvents(8s);
            return;
        }

        int32 leftHits = int32(leftFoot->AI()->GetData(DATA_HITS));
        int32 rightHits = int32(rightFoot->AI()->GetData(DATA_HITS));
        if (!leftHits && !rightHits)
        {
            SetBurningFeet(false);
            SetBalance(BALANCE_CENTER);
            return;
        }

        int32 turn = CalculateTurn(leftHits, rightHits);
        if (turn < 0)
            _achievementFailed = true;

        int32 newMove = NormalizeMove(_curMove + turn);
        if (newMove != _curMove)
        {
            SetBurningFeet(false);
            _curMove = newMove;
            Position const& pos = RhyolithMovePos[_curMove];
            controller->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), 0.0f);
        }
        else
            SetBurningFeet(true);
    }

    int32 CalculateTurn(int32 left, int32 right)
    {
        int32 diff = right - left;
        if (diff > -3 && diff < 3)
            return 0;

        diff = std::clamp(diff / 2, -6, 6);

        // Balance bar: 0 is fully left, 50 fully right
        int32 energy = std::clamp(int32((diff + 6) * 4.1666666f), 0, int32(BALANCE_MAX));
        SetBalance(energy);
        return diff;
    }

    // The balance bar shown to the raid
    void SetBalance(int32 balance)
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                player->SetPower(POWER_ALTERNATE_POWER, balance);
    }

    static int32 NormalizeMove(int32 move)
    {
        int32 const count = int32(RHYOLITH_MAX_MOVE);
        return ((move % count) + count) % count;
    }

    void EnterPhaseTwo()
    {
        _phaseTwo = true;
        me->StopMoving();
        events.Reset();

        // His armor is gone: a new, fully damageable Lord Rhyolith takes over with the remaining health
        if (Creature* rhyolith = me->SummonCreature(NPC_RHYOLITH_PHASE_TWO, me->GetPosition()))
        {
            rhyolith->RemoveAllAuras();
            rhyolith->SetHealth(std::min(me->GetHealth(), rhyolith->GetMaxHealth()));
            rhyolith->LowerPlayerDamageReq(rhyolith->GetMaxHealth());
            rhyolith->CastSpell(rhyolith, SPELL_IMMOLATION, true);
            DoZoneInCombat(rhyolith);
        }

        summons.DespawnEntry(NPC_VOLCANO);
        summons.DespawnEntry(NPC_LIQUID_OBSIDIAN);
        me->AttackStop();
        me->SetVisible(false);

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ERUPTION_DAMAGE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BALANCE_BAR);

        if (Creature* controller = ObjectAccessor::GetCreature(*me, _controllerGUID))
            controller->DespawnOrUnsummon();
        for (uint32 entry : { NPC_LEFT_FOOT, NPC_RIGHT_FOOT })
            if (Creature* foot = GetFoot(entry))
                foot->DespawnOrUnsummon();
    }

    ObjectGuid _controllerGUID;
    ObjectGuid _phaseTwoKillerGUID;
    int32 _curMove;
    bool _achievementFailed;
    bool _phaseTwo;
};

// 53772 - Lord Rhyolith (second phase)
struct npc_lord_rhyolith_rhyolith : public ScriptedAI
{
    npc_lord_rhyolith_rhyolith(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // The encounter itself is reset by the boss
        me->DespawnOrUnsummon();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP, 10s);
    }

    void JustDied(Unit* killer) override
    {
        if (!_instance)
            return;

        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BALANCE_BAR);
        if (Creature* boss = me->FindNearestCreature(NPC_LORD_RHYOLITH, 100.0f))
        {
            if (boss->IsAIEnabled())
            {
                boss->AI()->SetGUID(killer ? killer->GetGUID() : ObjectGuid::Empty, ACTION_PHASE_TWO_DIED);
                boss->AI()->DoAction(ACTION_PHASE_TWO_DIED);
            }
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        if (Creature* boss = me->FindNearestCreature(NPC_LORD_RHYOLITH, 100.0f))
            if (boss->IsAIEnabled())
                boss->AI()->Talk(SAY_SLAY);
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
            if (eventId == EVENT_CONCUSSIVE_STOMP)
            {
                DoCastAOE(SPELL_CONCUSSIVE_STOMP);
                _events.Repeat(35s, 40s);
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// Base for both legs: they count the hits taken over the last three seconds and share one health pool
struct npc_lord_rhyolith_foot : public ScriptedAI
{
    npc_lord_rhyolith_foot(Creature* creature, uint32 otherFoot) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _otherFoot(otherFoot),
        _hitsTimer(1s)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        _hits.fill(0);
    }

    void Reset() override
    {
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
        _hits.fill(0);
        _hitsTimer = 1s;
        if (!me->HasAura(SPELL_OBSIDIAN_ARMOR))
            DoCastSelf(SPELL_OBSIDIAN_ARMOR, CastSpellExtraArgs(true).AddSpellMod(SPELLVALUE_AURA_STACK, OBSIDIAN_ARMOR_STACKS));
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (Creature* boss = me->FindNearestCreature(NPC_LORD_RHYOLITH, 300.0f))
            DoZoneInCombat(boss);
        if (Creature* foot = me->FindNearestCreature(_otherFoot, 300.0f))
            DoZoneInCombat(foot);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type != DATA_HITS)
            return 0;

        uint32 value = 0;
        for (uint32 hits : _hits)
            value += hits;
        return value;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!me->IsAlive() || attacker == me)
            return;

        ++_hits[0];

        if (_instance)
            _instance->SetData(DATA_RHYOLITH_HEALTH_SHARED, me->GetHealth() > damage ? uint32(me->GetHealth() - damage) : 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_hitsTimer <= Milliseconds(diff))
        {
            // Shift the per-second window
            for (size_t i = _hits.size() - 1; i > 0; --i)
                _hits[i] = _hits[i - 1];
            _hits[0] = 0;
            _hitsTimer = 1s;
        }
        else
            _hitsTimer -= Milliseconds(diff);

        if (_instance)
            if (uint32 sharedHealth = _instance->GetData(DATA_RHYOLITH_HEALTH_SHARED))
                me->SetHealth(std::min<uint64>(sharedHealth, me->GetMaxHealth()));
    }

private:
    InstanceScript* _instance;
    uint32 _otherFoot;
    std::array<uint32, 3> _hits;
    Milliseconds _hitsTimer;
};

// 52577 - Left Foot
struct npc_lord_rhyolith_left_foot : public npc_lord_rhyolith_foot
{
    npc_lord_rhyolith_left_foot(Creature* creature) : npc_lord_rhyolith_foot(creature, NPC_RIGHT_FOOT) { }
};

// 53087 - Right Foot
struct npc_lord_rhyolith_right_foot : public npc_lord_rhyolith_foot
{
    npc_lord_rhyolith_right_foot(Creature* creature) : npc_lord_rhyolith_foot(creature, NPC_LEFT_FOOT) { }
};

// 52582 - Volcano
struct npc_lord_rhyolith_volcano : public ScriptedAI
{
    npc_lord_rhyolith_volcano(Creature* creature) : ScriptedAI(creature), _heated(false)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The reference only ran this once the volcano entered combat, which a non attackable summon never does
        DoCastSelf(SPELL_VOLCANO_SMOKE, true);
        _events.ScheduleEvent(EVENT_CHECK_RHYOLITH, 3s);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_HEATED_VOLCANO || _heated)
            return;

        _heated = true;
        me->RemoveAurasDueToSpell(SPELL_VOLCANO_SMOKE);
        _events.ScheduleEvent(EVENT_ERUPTION, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ERUPTION:
                    DoCastSelf(SPELL_ERUPTION, true);
                    break;
                case EVENT_CHECK_RHYOLITH:
                {
                    // Lord Rhyolith walking over a volcano crushes it into a crater; an active one melts his armor
                    Creature* rhyolith = me->FindNearestCreature(NPC_LORD_RHYOLITH, 5.0f);
                    if (!rhyolith || !rhyolith->IsAIEnabled() || !rhyolith->IsEngaged() || !rhyolith->IsVisible())
                    {
                        _events.Repeat(1s);
                        break;
                    }

                    if (_heated)
                    {
                        rhyolith->AI()->DoAction(ACTION_ADD_MOLTEN_ARMOR);
                        rhyolith->AI()->DoAction(ACTION_REMOVE_OBSIDIAN_ARMOR);
                    }

                    rhyolith->SummonCreature(NPC_CRATER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60s);
                    if (IsHeroic())
                    {
                        // Heroic: Liquid Obsidian crawls towards him from the edge of the plateau
                        std::vector<uint32> spots;
                        for (uint32 i = 0; i < RHYOLITH_MAX_MOVE; ++i)
                            if (rhyolith->GetDistance2d(RhyolithMovePos[i].GetPositionX(), RhyolithMovePos[i].GetPositionY()) > 10.0f)
                                spots.push_back(i);
                        Trinity::Containers::RandomResize(spots, 5);
                        for (uint32 spot : spots)
                            rhyolith->SummonCreature(NPC_LIQUID_OBSIDIAN, RhyolithMovePos[spot]);
                    }

                    me->DespawnOrUnsummon(500ms);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _heated;
};

// 52866 - Crater
struct npc_lord_rhyolith_crater : public ScriptedAI
{
    npc_lord_rhyolith_crater(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_EXPLOSION, true);
        DoCastSelf(SPELL_MAGMA, true);
        _events.ScheduleEvent(EVENT_MAGMA_FLOW, 20s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MAGMA_FLOW:
                    DoCastSelf(SPELL_LAVA_TUBE, true);
                    _events.ScheduleEvent(EVENT_MAGMA_FLOW_START, 3s);
                    break;
                case EVENT_MAGMA_FLOW_START:
                    DoCastSelf(SPELL_MAGMA_FLOW, true);
                    _events.ScheduleEvent(EVENT_MAGMA_FLOW_END, 15s);
                    break;
                case EVENT_MAGMA_FLOW_END:
                    me->RemoveAurasDueToSpell(SPELL_LAVA_TUBE);
                    me->RemoveAurasDueToSpell(SPELL_MAGMA_FLOW);
                    me->RemoveAllDynObjects();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 52619 - Liquid Obsidian
struct npc_lord_rhyolith_liquid_obsidian : public ScriptedAI
{
    npc_lord_rhyolith_liquid_obsidian(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeedRate(MOVE_RUN, 0.3f);
        me->SetSpeedRate(MOVE_WALK, 0.3f);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_START_MOVE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_MOVE:
                    if (Creature* rhyolith = me->FindNearestCreature(NPC_LORD_RHYOLITH, 300.0f))
                    {
                        me->GetMotionMaster()->MoveFollow(rhyolith, 0.0f, 0.0f);
                        _events.ScheduleEvent(EVENT_CHECK_RHYOLITH, 1s);
                    }
                    break;
                case EVENT_CHECK_RHYOLITH:
                    // Reaching him restores part of his armor
                    if (Creature* rhyolith = me->FindNearestCreature(NPC_LORD_RHYOLITH, 5.0f))
                    {
                        me->CastSpell(rhyolith, SPELL_FUSE, true);
                        me->DespawnOrUnsummon(500ms);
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
};

// 53211 - Spark of Rhyolith
struct npc_lord_rhyolith_spark_of_rhyolith : public ScriptedAI
{
    npc_lord_rhyolith_spark_of_rhyolith(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_START_MOVE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_MOVE:
                    DoCastSelf(SPELL_IMMOLATION_SPARK, true);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        me->GetMotionMaster()->MoveChase(victim);
                    _events.ScheduleEvent(EVENT_INFERNAL_RAGE, 5s);
                    break;
                case EVENT_INFERNAL_RAGE:
                    DoCastSelf(SPELL_INFERNAL_RAGE, true);
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 52620 - Fragment of Rhyolith
struct npc_lord_rhyolith_fragment_of_rhyolith : public ScriptedAI
{
    npc_lord_rhyolith_fragment_of_rhyolith(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
        _events.Reset();
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* rhyolith = me->FindNearestCreature(NPC_LORD_RHYOLITH, 5.0f))
            if (rhyolith->IsAIEnabled())
                rhyolith->AI()->DoAction(ACTION_REMOVE_MOLTEN_ARMOR);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_START_MOVE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_START_MOVE)
                continue;

            DoCastSelf(SPELL_MELTDOWN, true);
            me->SetReactState(REACT_AGGRESSIVE);
            if (Unit* victim = me->GetVictim())
                me->GetMotionMaster()->MoveChase(victim);
        }
    }

private:
    EventMap _events;
};

// 97282 - Concussive Stomp
class spell_lord_rhyolith_conclusive_stomp : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || caster->GetEntry() != NPC_LORD_RHYOLITH)
            return;

        // Two or three new volcanoes rise, never right under him
        std::vector<uint32> spots;
        for (uint32 i = 0; i < RHYOLITH_MAX_VOLCANO; ++i)
            if (caster->GetDistance2d(RhyolithVolcanoPos[i].GetPositionX(), RhyolithVolcanoPos[i].GetPositionY()) > 5.0f)
                spots.push_back(i);
        Trinity::Containers::RandomResize(spots, urand(2, 3));
        for (uint32 spot : spots)
            caster->CastSpell(RhyolithVolcanoPos[spot], SPELL_VOLCANIC_BIRTH, true);
    }

    void HandleAfterCast()
    {
        // Legendary staff questline: the stomp charges the Dull Rhyolite Focus
        std::list<Creature*> foci;
        GetCaster()->GetCreatureListWithEntryInGrid(foci, NPC_DULL_RHYOLITH_FOCUS, 100.0f);
        for (Creature* focus : foci)
        {
            focus->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            focus->SetUninteractible(false);
            focus->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            focus->CastSpell(focus, SPELL_TRANSFORM_CHARGED_RHYOLITH_FOCUS, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lord_rhyolith_conclusive_stomp::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_lord_rhyolith_conclusive_stomp::HandleAfterCast);
    }
};

// 97225 - Magma Flow
class spell_lord_rhyolith_magma_flow : public AuraScript
{
    void PeriodicTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // Four lines of lava creep away from the crater
        ++_count;
        for (float angle = 0.0f; angle < 2 * float(M_PI); angle += float(M_PI) / 2)
        {
            Position pos = caster->GetNearPosition(1.0f * _count, angle + frand(-0.05f, 0.05f));
            caster->CastSpell(pos, SPELL_MAGMA_FLOW_AREA, true);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_lord_rhyolith_magma_flow::PeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    uint8 _count = 0;
};

// 99875 - Fuse
class spell_lord_rhyolith_fuse : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Creature* rhyolith = GetHitCreature())
            if (rhyolith->GetEntry() == NPC_LORD_RHYOLITH && rhyolith->IsAIEnabled())
                rhyolith->AI()->DoAction(ACTION_ADD_OBSIDIAN_ARMOR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lord_rhyolith_fuse::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 98034 - Drink Magma
class spell_lord_rhyolith_drink_magma : public SpellScript
{
    void HandleAfterCast()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_MOLTEN_SPEW, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_lord_rhyolith_drink_magma::HandleAfterCast);
    }
};

// 98276 - Lava Strike
class spell_lord_rhyolith_lava_strike : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 6 : 3);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_LAVA_STRIKE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lord_rhyolith_lava_strike::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_lord_rhyolith_lava_strike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Not an Ambi-Turner: Lord Rhyolith must never be turned left
class achievement_not_an_ambi_turner : public AchievementCriteriaScript
{
    public:
        achievement_not_an_ambi_turner() : AchievementCriteriaScript("achievement_not_an_ambi_turner") { }

        bool OnCheck(Player* /*source*/, Unit* target) override
        {
            if (!target || target->GetEntry() != NPC_LORD_RHYOLITH || !target->IsAIEnabled())
                return false;

            return target->GetAI()->GetData(DATA_AMBI_TURNER) != 0;
        }
};

void AddSC_boss_lord_rhyolith()
{
    RegisterFirelandsAI(boss_lord_rhyolith);
    RegisterFirelandsAI(npc_lord_rhyolith_rhyolith);
    RegisterFirelandsAI(npc_lord_rhyolith_left_foot);
    RegisterFirelandsAI(npc_lord_rhyolith_right_foot);
    RegisterFirelandsAI(npc_lord_rhyolith_volcano);
    RegisterFirelandsAI(npc_lord_rhyolith_crater);
    RegisterFirelandsAI(npc_lord_rhyolith_spark_of_rhyolith);
    RegisterFirelandsAI(npc_lord_rhyolith_fragment_of_rhyolith);
    RegisterFirelandsAI(npc_lord_rhyolith_liquid_obsidian);
    RegisterSpellScript(spell_lord_rhyolith_conclusive_stomp);
    RegisterSpellScript(spell_lord_rhyolith_magma_flow);
    RegisterSpellScript(spell_lord_rhyolith_fuse);
    RegisterSpellScript(spell_lord_rhyolith_drink_magma);
    RegisterSpellScript(spell_lord_rhyolith_lava_strike);
    new achievement_not_an_ambi_turner();
}
