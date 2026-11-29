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
#include "siege_of_orgrimmar.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "AreaTriggerDataStore.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <list>
#include <set>
#include <utility>
#include <vector>

enum IronJuggernautTexts
{
    SAY_SIEGE_MODE                  = 0, // raid boss emote
    SAY_ASSAULT_MODE                = 1, // raid boss emote
    SAY_CRAWLER_MINE_TARGET         = 2  // raid boss whisper to the targeted player
};

enum IronJuggernautSpells
{
    SPELL_BERSERK                   = 26662,

    // Assault Mode
    SPELL_FLAME_VENTS               = 144464,

    SPELL_BORER_DRILL               = 144209, // cast at the right claw, summons the drills
    SPELL_BORER_DRILL_VISUAL        = 144296,
    SPELL_BORER_DRILL_AURA          = 144221, // on the drill: areatrigger 1110 + periodic 144220 (more areatriggers 1110)
    SPELL_BORER_DRILL_DAMAGE        = 144218,

    SPELL_SCATTER_LASER_FORCE       = 144460, // force cast of 144456 on the Tail Gun -> 144458 -> 144459 Laser Burn

    SPELL_MORTAR_BLAST_FORCE        = 145407, // force cast of 144315 on the Top Cannon
    SPELL_MORTAR_BLAST_MISSILE      = 146027, // -> 144316 damage at the destination

    SPELL_CRAWLER_MINE_AOE          = 144673, // the boss picks the targets
    SPELL_CRAWLER_MINE_SUMMON       = 144705, // cast by the target, summons the Crawler Mine dummy 72060
    SPELL_DETONATION_SEQUENCE       = 144718, // 15 second fuse on a landed mine
    SPELL_CRAWLER_MINE_BLAST        = 144766,
    SPELL_GROUND_POUND              = 144776, // a player jumps on the mine, -> 144791
    SPELL_ENGULFED_EXPLOSION        = 144791,

    SPELL_RICOCHET                  = 144356, // heroic and above: areatrigger 1065 + Disappear (149501) on the Sawblade
    SPELL_RICOCHET_AURA             = 144375, // areatrigger 1065 on the thrown sawblade
    SPELL_RICOCHET_DAMAGE           = 144327,
    SPELL_DISAPPEAR_REMOVE          = 149502, // shows the Sawblade on the boss again

    // Siege Mode
    SPELL_SEISMIC_ACTIVITY          = 144483,
    SPELL_SHOCK_PULSE               = 144485,

    SPELL_DEMOLISHER_CANNONS        = 144199, // periodic on a Cannon -> 144198
    SPELL_DEMOLISHER_CANNONS_MISSILE = 144153, // -> 144154 damage at the destination

    SPELL_CUTTER_LASER_RAY          = 144576, // Tail Gun on the Cutter Laser: areatrigger 1097
    SPELL_CUTTER_LASER_TARGET       = 146325,
    SPELL_CUTTER_LASER_DAMAGE       = 144918,

    SPELL_EXPLOSIVE_TAR             = 144492, // periodic on the boss, one missile per tick
    SPELL_EXPLOSIVE_TAR_MISSILE     = 144496, // -> 144497, summons an Explosive Tar
    SPELL_EXPLOSIVE_TAR_VISUAL      = 146191,
    SPELL_EXPLOSIVE_TAR_DAMAGE      = 144498,
    SPELL_TAR_EXPLOSION             = 144919,

    SPELL_MORTAR_BARRAGE            = 144555, // heroic and above: force cast of 144554 on the Top Cannon
    SPELL_MORTAR_BARRAGE_MISSILE    = 144553  // -> 144556 damage at the destination
};

enum IronJuggernautCreatures
{
    NPC_CANNON_LEFT                 = 71468,
    NPC_SAWBLADE                    = 71469, // seated on the boss
    NPC_TOP_CANNON                  = 71484,
    NPC_BORER_DRILL                 = 71906,
    NPC_CANNON_RIGHT                = 71913,
    NPC_TAIL_GUN                    = 71914,
    NPC_SAWBLADE_RICOCHET           = 71945, // the thrown sawblade
    NPC_EXPLOSIVE_TAR               = 71950,
    NPC_CUTTER_LASER                = 72026,
    NPC_CRAWLER_MINE                = 72050,
    NPC_CRAWLER_MINE_DUMMY          = 72060  // landing point, summoned by 144705
};

// AreaTriggerCreateProperties ids, from the misc values of the SPELL_AURA_AREA_TRIGGER effects
enum IronJuggernautAreaTriggers
{
    AT_RICOCHET                     = 1065,
    AT_CUTTER_LASER                 = 1097,
    AT_BORER_DRILL                  = 1110
};

enum IronJuggernautEvents
{
    // Boss
    EVENT_BERSERK                   = 1,
    EVENT_SIEGE_MODE,
    EVENT_ASSAULT_MODE,
    EVENT_FLAME_VENTS,
    EVENT_BORER_DRILL,
    EVENT_SCATTER_LASER,
    EVENT_MORTAR_BLAST,
    EVENT_CRAWLER_MINE,
    EVENT_RICOCHET,
    EVENT_DEMOLISHER_CANNONS,
    EVENT_SHOCK_PULSE,
    EVENT_CUTTER_LASER,
    EVENT_EXPLOSIVE_TAR,
    EVENT_MORTAR_BARRAGE,

    // Adds
    EVENT_FOLLOW_TARGET,
    EVENT_PERIODIC_DAMAGE,
    EVENT_CHECK_CUTTER_LASER,
    EVENT_THROW_SAWBLADE,
    EVENT_RICOCHET_HIT
};

enum IronJuggernautActions
{
    ACTION_DEMOLISHER_CANNONS       = 1
};

enum IronJuggernautMisc
{
    GUID_CRAWLER_MINE_DUMMY         = 1, // SetGUID on the boss
    GUID_FOLLOW_TARGET              = 2, // SetGUID on the Borer Drill and the Cutter Laser

    POINT_RICOCHET_END              = 1
};

enum IronJuggernautPhases : uint8
{
    PHASE_NONE                      = 0,
    PHASE_ASSAULT,
    PHASE_SIEGE
};

// Seats of vehicle 2893
enum IronJuggernautSeats : int8
{
    SEAT_TOP_CANNON                 = 0,
    SEAT_SAWBLADE                   = 1,
    SEAT_CANNON_RIGHT               = 2,
    SEAT_CANNON_LEFT                = 3,
    SEAT_TAIL_GUN                   = 4
};

constexpr int32 MAX_ENERGY = 100;
constexpr Milliseconds ASSAULT_ENERGY_TICK = 1200ms; // +1 energy: 120 seconds of Assault Mode
constexpr Milliseconds SIEGE_ENERGY_TICK = 600ms;    // -1 energy: 60 seconds of Siege Mode

constexpr float BOSS_COMBAT_REACH = 15.0f;
// Negative SelectTarget distance: only players outside the boss' combat reach plus this distance count as ranged
constexpr float RANGED_TARGET_DIST = 1.0f;
constexpr float MAX_HOME_DISTANCE = 60.0f;
constexpr float CLAW_DISTANCE = 13.0f;
constexpr float CLAW_ANGLE = 0.3f;

constexpr uint32 MAX_CRAWLER_MINES = 3;
constexpr uint32 BORER_DRILL_COUNT = 3;
constexpr uint32 RICOCHET_TARGET_COUNT = 2;
// Map::Is25ManRaid() is never true on the 7.3.5 raid difficulties, so the 10-player values apply
constexpr uint32 SCATTER_LASER_COUNT_10 = 1;
constexpr uint32 SCATTER_LASER_COUNT_25 = 3;
constexpr uint32 DEMOLISHER_CANNONS_COUNT_10 = 3;
constexpr uint32 DEMOLISHER_CANNONS_COUNT_25 = 5;

constexpr float CUTTER_LASER_RADIUS = 2.0f;
constexpr float EXPLOSIVE_TAR_RADIUS = 4.0f;
constexpr float EXPLOSIVE_TAR_RANDOM_RADIUS = 25.0f;
constexpr float RICOCHET_HIT_LENGTH = 10.0f;
constexpr float RICOCHET_HIT_WIDTH = 2.0f;
constexpr float RICOCHET_VELOCITY = 20.0f;

namespace
{
    Creature* GetIronJuggernaut(WorldObject const* searcher)
    {
        if (InstanceScript* instance = searcher->GetInstanceScript())
            return instance->GetCreature(DATA_IRON_JUGGERNAUT);

        return nullptr;
    }

    // The areatrigger auras need server-side create properties that no 7.3.5 dump provides; skip the cast instead of
    // logging an error for every drill, laser and sawblade when they are missing.
    bool HasAreaTriggerData(uint32 createPropertiesId)
    {
        return sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = createPropertiesId, .IsCustom = false }) != nullptr;
    }

    // Under the left or right claw of the Iron Juggernaut
    Position GetClawPosition(Creature* juggernaut, bool left)
    {
        return juggernaut->GetNearPosition(CLAW_DISTANCE, left ? CLAW_ANGLE : -CLAW_ANGLE);
    }

    // Up to count random players from the boss' threat list, the ones out of melee range first
    std::list<Unit*> SelectRangedFirst(Creature* juggernaut, uint32 count)
    {
        std::list<Unit*> targets;
        if (!juggernaut->IsAIEnabled())
            return targets;

        juggernaut->AI()->SelectTargetList(targets, count, SelectTargetMethod::Random, 0, -RANGED_TARGET_DIST, true);
        if (targets.size() >= count)
            return targets;

        std::list<Unit*> everyone;
        juggernaut->AI()->SelectTargetList(everyone, std::numeric_limits<uint32>::max(), SelectTargetMethod::Random, 0, 0.0f, true);
        for (Unit* target : everyone)
        {
            if (targets.size() >= count)
                break;

            if (std::find(targets.begin(), targets.end(), target) == targets.end())
                targets.push_back(target);
        }

        return targets;
    }

    // Keeps the creature out of the fight: the Iron Juggernaut's parts and ground effects only cast spells
    void SetUpPassiveHelper(Creature* creature)
    {
        creature->SetReactState(REACT_PASSIVE);
        // Not immune to players: these creatures cast the damaging spells themselves
        creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
    }
}

// 71466 - Iron Juggernaut
struct boss_iron_juggernaut : public BossAI
{
    boss_iron_juggernaut(Creature* creature) : BossAI(creature, DATA_IRON_JUGGERNAUT), _phase(PHASE_NONE), _energyTimer(0ms)
    {
        me->setActive(true);
        SetSize();
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        InstallPassengers();
    }

    void Reset() override
    {
        _Reset();

        _phase = PHASE_NONE;
        _energyTimer = ASSAULT_ENERGY_TICK;

        SetSize();
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, MAX_ENERGY);
        me->SetPower(POWER_ENERGY, 0);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetReactState(REACT_DEFENSIVE);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustReachedHome() override
    {
        _JustReachedHome();

        // _Reset() despawned them at the evade; the old passengers have left their seats by now
        InstallPassengers();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        if (me->IsInEvadeMode()) // required bosses not defeated
            return;

        // Vol'jin and Baine Bloodhoof
        instance->SetData(DATA_IRON_JUGGERNAUT_START, DONE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        me->SetReactState(REACT_AGGRESSIVE);
        events.ScheduleEvent(EVENT_BERSERK, IsHeroicOrHigher() ? 8min : 10min);
        EnterAssaultMode(false);

        DoZoneInCombat();
    }

    void JustSummoned(Creature* summon) override
    {
        // None of the summons fights: they must not be zoned into combat
        summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_SAWBLADE_RICOCHET && me->IsAlive())
            DoCastSelf(SPELL_DISAPPEAR_REMOVE, true);

        BossAI::SummonedCreatureDespawn(summon);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == GUID_CRAWLER_MINE_DUMMY)
            SpawnCrawlerMine(guid);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();

        // Vol'jin, Baine Bloodhoof and General Nazgrim
        instance->SetData(DATA_IRON_JUGGERNAUT_DEAD, DONE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->GetDistance(me->GetHomePosition()) > MAX_HOME_DISTANCE)
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        UpdateEnergy(Milliseconds(diff));

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_SIEGE_MODE:
                    EnterSiegeMode();
                    break;
                case EVENT_ASSAULT_MODE:
                    EnterAssaultMode(true);
                    break;
                case EVENT_FLAME_VENTS:
                    DoCastVictim(SPELL_FLAME_VENTS);
                    events.Repeat(10s);
                    break;
                case EVENT_BORER_DRILL:
                    DoCastSelf(SPELL_BORER_DRILL_VISUAL, true);
                    me->CastSpell(GetClawPosition(me, false), SPELL_BORER_DRILL);
                    events.Repeat(17s);
                    break;
                case EVENT_MORTAR_BLAST:
                    DoCastSelf(SPELL_MORTAR_BLAST_FORCE);
                    events.Repeat(7s);
                    break;
                case EVENT_SCATTER_LASER:
                    DoCastSelf(SPELL_SCATTER_LASER_FORCE);
                    events.Repeat(11500ms);
                    break;
                case EVENT_CRAWLER_MINE:
                    DoCastSelf(SPELL_CRAWLER_MINE_AOE);
                    if (_phase == PHASE_ASSAULT)
                        events.Repeat(30s);
                    break;
                case EVENT_RICOCHET:
                    DoCastSelf(SPELL_RICOCHET);
                    events.Repeat(20s);
                    break;
                case EVENT_DEMOLISHER_CANNONS:
                {
                    uint32 cannonEntry = urand(0, 1) ? NPC_CANNON_LEFT : NPC_CANNON_RIGHT;
                    summons.DoAction(ACTION_DEMOLISHER_CANNONS, EntryCheckPredicate(cannonEntry));
                    events.Repeat(9500ms);
                    break;
                }
                case EVENT_SHOCK_PULSE:
                    DoCastSelf(SPELL_SHOCK_PULSE);
                    events.Repeat(16500ms);
                    events.ScheduleEvent(EVENT_CRAWLER_MINE, 7s);
                    break;
                case EVENT_CUTTER_LASER:
                    CutterLaser();
                    break;
                case EVENT_EXPLOSIVE_TAR:
                    DoCastSelf(SPELL_EXPLOSIVE_TAR);
                    events.Repeat(30s);
                    break;
                case EVENT_MORTAR_BARRAGE:
                    DoCastSelf(SPELL_MORTAR_BARRAGE);
                    events.Repeat(30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void SetSize()
    {
        // The model has no creature_model_info: without this every melee player would count as ranged
        me->SetBoundingRadius(BOSS_COMBAT_REACH);
        me->SetCombatReach(BOSS_COMBAT_REACH);
    }

    void InstallPassengers()
    {
        if (!me->IsInWorld() || !me->IsAlive() || !me->GetVehicleKit() || summons.HasEntry(NPC_TOP_CANNON))
            return;

        static constexpr std::pair<uint32, int8> Passengers[] =
        {
            { NPC_TOP_CANNON,   SEAT_TOP_CANNON   },
            { NPC_SAWBLADE,     SEAT_SAWBLADE     },
            { NPC_CANNON_RIGHT, SEAT_CANNON_RIGHT },
            { NPC_CANNON_LEFT,  SEAT_CANNON_LEFT  },
            { NPC_TAIL_GUN,     SEAT_TAIL_GUN     }
        };

        for (auto const& [entry, seat] : Passengers)
            if (Creature* passenger = me->SummonCreature(entry, me->GetPosition()))
                passenger->EnterVehicle(me, seat);
    }

    void UpdateEnergy(Milliseconds diff)
    {
        if (_phase == PHASE_NONE)
            return;

        if (_energyTimer > diff)
        {
            _energyTimer -= diff;
            return;
        }

        int32 energy = me->GetPower(POWER_ENERGY);
        if (_phase == PHASE_ASSAULT)
        {
            _energyTimer = ASSAULT_ENERGY_TICK;
            if (energy >= MAX_ENERGY)
                return;

            me->SetPower(POWER_ENERGY, ++energy);
            if (energy >= MAX_ENERGY)
            {
                Talk(SAY_SIEGE_MODE);
                events.ScheduleEvent(EVENT_SIEGE_MODE, 1s);
            }
        }
        else
        {
            _energyTimer = SIEGE_ENERGY_TICK;
            if (energy <= 0)
                return;

            me->SetPower(POWER_ENERGY, --energy);
            if (energy <= 0)
            {
                Talk(SAY_ASSAULT_MODE);
                events.ScheduleEvent(EVENT_ASSAULT_MODE, 1s);
            }
        }
    }

    void EnterAssaultMode(bool fromSiege)
    {
        _phase = PHASE_ASSAULT;
        _energyTimer = ASSAULT_ENERGY_TICK;

        if (fromSiege)
        {
            // UpdateVictim() picks the new victim on the next update
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveAurasDueToSpell(SPELL_SEISMIC_ACTIVITY);

            events.CancelEvent(EVENT_SHOCK_PULSE);
            events.CancelEvent(EVENT_DEMOLISHER_CANNONS);
            events.CancelEvent(EVENT_CUTTER_LASER);
            events.CancelEvent(EVENT_EXPLOSIVE_TAR);
            events.CancelEvent(EVENT_CRAWLER_MINE);
            events.CancelEvent(EVENT_MORTAR_BARRAGE);
        }

        events.ScheduleEvent(EVENT_FLAME_VENTS, 9s);
        events.ScheduleEvent(EVENT_BORER_DRILL, 17s);
        events.ScheduleEvent(EVENT_MORTAR_BLAST, 7s);
        events.ScheduleEvent(EVENT_SCATTER_LASER, 11500ms);
        events.ScheduleEvent(EVENT_CRAWLER_MINE, 30s);
        events.ScheduleEvent(EVENT_DEMOLISHER_CANNONS, 9500ms);

        if (IsHeroicOrHigher())
            events.ScheduleEvent(EVENT_RICOCHET, 15s);
    }

    void EnterSiegeMode()
    {
        _phase = PHASE_SIEGE;
        _energyTimer = SIEGE_ENERGY_TICK;

        // The boss stands still and stops meleeing while in Siege Mode
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->Clear();
        me->StopMoving();

        events.CancelEvent(EVENT_FLAME_VENTS);
        events.CancelEvent(EVENT_BORER_DRILL);
        events.CancelEvent(EVENT_SCATTER_LASER);
        events.CancelEvent(EVENT_MORTAR_BLAST);
        events.CancelEvent(EVENT_CRAWLER_MINE);
        events.CancelEvent(EVENT_DEMOLISHER_CANNONS);
        events.CancelEvent(EVENT_RICOCHET);

        DoCastSelf(SPELL_SEISMIC_ACTIVITY);

        events.ScheduleEvent(EVENT_SHOCK_PULSE, 16500ms);
        events.ScheduleEvent(EVENT_DEMOLISHER_CANNONS, 9500ms);
        events.ScheduleEvent(EVENT_CUTTER_LASER, 25s);
        events.ScheduleEvent(EVENT_EXPLOSIVE_TAR, 7s);

        if (IsHeroicOrHigher())
            events.ScheduleEvent(EVENT_MORTAR_BARRAGE, 20s);
    }

    void SpawnCrawlerMine(ObjectGuid const& dummyGuid)
    {
        Creature* dummy = ObjectAccessor::GetCreature(*me, dummyGuid);
        if (!dummy)
            return;

        if (Creature* mine = me->SummonCreature(NPC_CRAWLER_MINE, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60s))
            mine->GetMotionMaster()->MoveJump(dummy->GetPosition(), 20.0f, 10.0f);
    }

    void CutterLaser()
    {
        std::list<Unit*> targets = SelectRangedFirst(me, 1);
        if (targets.empty())
            return;

        Unit* target = targets.front();
        Creature* laser = me->SummonCreature(NPC_CUTTER_LASER, target->GetRandomNearPosition(3.0f), TEMPSUMMON_TIMED_DESPAWN, 10s);
        if (!laser)
            return;

        laser->AddAura(SPELL_CUTTER_LASER_TARGET, target);
        if (laser->IsAIEnabled())
            laser->AI()->SetGUID(target->GetGUID(), GUID_FOLLOW_TARGET);

        // The ray from the Tail Gun is the areatrigger aura's visual
        if (HasAreaTriggerData(AT_CUTTER_LASER))
            if (Creature* tailGun = me->FindNearestCreature(NPC_TAIL_GUN, 50.0f))
                tailGun->CastSpell(laser, SPELL_CUTTER_LASER_RAY, true);
    }

    uint8 _phase;
    Milliseconds _energyTimer;
};

// 71468, 71913 - Cannon
// 71484 - Top Cannon
// 71914 - Tail Gun
// 71469 - Sawblade
struct npc_iron_juggernaut_cannon : public ScriptedAI
{
    explicit npc_iron_juggernaut_cannon(Creature* creature) : ScriptedAI(creature)
    {
        SetUpPassiveHelper(me);
        SetCombatMovement(false);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_DEMOLISHER_CANNONS)
            DoCastSelf(SPELL_DEMOLISHER_CANNONS);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71906 - Borer Drill
// 72026 - Cutter Laser
// Wait, then follow the player the boss picked
struct npc_iron_juggernaut_follower_base : public ScriptedAI
{
    npc_iron_juggernaut_follower_base(Creature* creature, Milliseconds followDelay, float speedRate) : ScriptedAI(creature),
        _followDelay(followDelay), _speedRate(speedRate)
    {
        SetUpPassiveHelper(me);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetSpeedRate(MOVE_RUN, _speedRate);
        _events.ScheduleEvent(EVENT_FOLLOW_TARGET, _followDelay);
        OnSummoned();
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == GUID_FOLLOW_TARGET)
            _targetGuid = guid;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_FOLLOW_TARGET)
            {
                if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid))
                    me->GetMotionMaster()->MoveFollow(target, 0.0f);
                OnFollowStarted();
            }
            else
                ExecuteEvent(eventId);
        }
    }

protected:
    virtual void OnSummoned() { }
    virtual void OnFollowStarted() { }
    virtual void ExecuteEvent(uint32 /*eventId*/) { }

    EventMap _events;

private:
    Milliseconds _followDelay;
    float _speedRate;
    ObjectGuid _targetGuid;
};

// 71906 - Borer Drill
struct npc_iron_juggernaut_borer_drill : public npc_iron_juggernaut_follower_base
{
    explicit npc_iron_juggernaut_borer_drill(Creature* creature) : npc_iron_juggernaut_follower_base(creature, 3s, 0.4f) { }

    void OnSummoned() override
    {
        // The damage comes from areatrigger 1110 (at_iron_juggernaut_borer_drill)
        if (HasAreaTriggerData(AT_BORER_DRILL))
            me->AddAura(SPELL_BORER_DRILL_AURA, me);
    }
};

// 72026 - Cutter Laser
struct npc_iron_juggernaut_cutter_laser : public npc_iron_juggernaut_follower_base
{
    explicit npc_iron_juggernaut_cutter_laser(Creature* creature) : npc_iron_juggernaut_follower_base(creature, 2s, 0.5f) { }

    void OnFollowStarted() override
    {
        _events.ScheduleEvent(EVENT_PERIODIC_DAMAGE, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_PERIODIC_DAMAGE)
            return;

        // Removed by spell_iron_juggernaut_cutter_laser_damage once the player is away from the laser
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, CUTTER_LASER_RADIUS);
        for (Player* player : players)
            if (!player->HasAura(SPELL_CUTTER_LASER_DAMAGE))
                me->AddAura(SPELL_CUTTER_LASER_DAMAGE, player);

        _events.Repeat(2s);
    }
};

// 72060 - Crawler Mine (landing point)
struct npc_iron_juggernaut_crawler_mine_dummy : public ScriptedAI
{
    explicit npc_iron_juggernaut_crawler_mine_dummy(Creature* creature) : ScriptedAI(creature)
    {
        SetUpPassiveHelper(me);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (Creature* juggernaut = GetIronJuggernaut(me))
            if (juggernaut->IsAIEnabled())
                juggernaut->AI()->SetGUID(me->GetGUID(), GUID_CRAWLER_MINE_DUMMY);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72050 - Crawler Mine
struct npc_iron_juggernaut_crawler_mine : public ScriptedAI
{
    explicit npc_iron_juggernaut_crawler_mine(Creature* creature) : ScriptedAI(creature), _exploded(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != EVENT_JUMP || _exploded)
            return;

        DoCastSelf(SPELL_DETONATION_SEQUENCE);
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        if (_exploded || !clicker->IsPlayer() || !me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        // No npc_spellclick_spells row exists, so nothing else checks the distance of the click
        if (!clicker->IsWithinDistInMap(me, INTERACTION_DISTANCE))
            return;

        _exploded = true;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_DETONATION_SEQUENCE);

        // The player absorbs the explosion, jumping onto the mine first when not standing on it
        if (clicker->GetExactDist(me) >= 1.0f)
            clicker->CastSpell(me, SPELL_GROUND_POUND, true);
        else
            clicker->CastSpell(me, SPELL_ENGULFED_EXPLOSION, true);

        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    bool _exploded;
};

// 71950 - Explosive Tar
struct npc_iron_juggernaut_explosive_tar : public ScriptedAI
{
    explicit npc_iron_juggernaut_explosive_tar(Creature* creature) : ScriptedAI(creature)
    {
        SetUpPassiveHelper(me);
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->AddAura(SPELL_EXPLOSIVE_TAR_VISUAL, me);
        _events.ScheduleEvent(EVENT_PERIODIC_DAMAGE, 2s);
        _events.ScheduleEvent(EVENT_CHECK_CUTTER_LASER, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PERIODIC_DAMAGE:
                {
                    // Removed by spell_iron_juggernaut_explosive_tar_damage once the player leaves the tar
                    std::list<Player*> players;
                    me->GetPlayerListInGrid(players, EXPLOSIVE_TAR_RADIUS);
                    for (Player* player : players)
                        if (!player->HasAura(SPELL_EXPLOSIVE_TAR_DAMAGE))
                            me->AddAura(SPELL_EXPLOSIVE_TAR_DAMAGE, player);
                    _events.Repeat(2s);
                    break;
                }
                case EVENT_CHECK_CUTTER_LASER:
                    // A Cutter Laser passing through the tar ignites it
                    if (me->FindNearestCreature(NPC_CUTTER_LASER, EXPLOSIVE_TAR_RADIUS))
                    {
                        _events.Reset();
                        DoCastSelf(SPELL_TAR_EXPLOSION, true);
                        me->DespawnOrUnsummon(500ms);
                        return;
                    }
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

// 71945 - Sawblade (Ricochet)
// Flies from the left claw through two players and back, hitting every player on its way once
struct npc_iron_juggernaut_sawblade_ricochet : public ScriptedAI
{
    explicit npc_iron_juggernaut_sawblade_ricochet(Creature* creature) : ScriptedAI(creature)
    {
        SetUpPassiveHelper(me);
        me->SetDisableGravity(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_THROW_SAWBLADE, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_RICOCHET_END)
            me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_THROW_SAWBLADE:
                    Throw();
                    _events.ScheduleEvent(EVENT_RICOCHET_HIT, 100ms);
                    break;
                case EVENT_RICOCHET_HIT:
                    HitPlayersInPath();
                    _events.Repeat(100ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void Throw()
    {
        if (HasAreaTriggerData(AT_RICOCHET))
            me->AddAura(SPELL_RICOCHET_AURA, me);

        Creature* juggernaut = GetIronJuggernaut(me);
        std::list<Unit*> targets;
        if (juggernaut)
            targets = SelectRangedFirst(juggernaut, RICOCHET_TARGET_COUNT);

        if (targets.empty())
        {
            me->DespawnOrUnsummon();
            return;
        }

        Position clawPos = GetClawPosition(juggernaut, true);

        std::vector<G3D::Vector3> path;
        path.emplace_back(clawPos.GetPositionX(), clawPos.GetPositionY(), clawPos.GetPositionZ());
        for (Unit* target : targets)
            path.emplace_back(target->GetPositionX(), target->GetPositionY(), clawPos.GetPositionZ());
        path.emplace_back(clawPos.GetPositionX(), clawPos.GetPositionY(), clawPos.GetPositionZ());

        me->GetMotionMaster()->LaunchMoveSpline([path = std::move(path)](Movement::MoveSplineInit& init)
        {
            for (G3D::Vector3 const& point : path)
                init.Path().push_back(point);

            init.SetWalk(false);
            init.SetSmooth();
            init.SetVelocity(RICOCHET_VELOCITY);
        }, POINT_RICOCHET_END);
    }

    void HitPlayersInPath()
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, RICOCHET_HIT_LENGTH);

        for (Player* player : players)
        {
            if (_hitTargets.count(player->GetGUID()))
                continue;

            // Within the blade's width of its line of flight
            float angle = me->GetRelativeAngle(player);
            if (std::fabs(std::sin(angle)) * me->GetExactDist2d(player) >= RICOCHET_HIT_WIDTH)
                continue;

            if (me->GetExactDist(player) > RICOCHET_HIT_LENGTH)
                continue;

            _hitTargets.insert(player->GetGUID());
            player->CastSpell(player, SPELL_RICOCHET_DAMAGE, CastSpellExtraArgs(true).SetOriginalCaster(me->GetGUID()));
        }
    }

    EventMap _events;
    std::set<ObjectGuid> _hitTargets;
};

// 144209 - Borer Drill
class spell_iron_juggernaut_borer_drill : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        WorldLocation const* dest = GetHitDest();
        if (!dest)
            return;

        Creature* caster = GetCaster()->ToCreature();
        for (Unit* target : SelectRangedFirst(caster, BORER_DRILL_COUNT))
        {
            if (Creature* drill = caster->SummonCreature(NPC_BORER_DRILL, dest->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 20s))
                if (drill->IsAIEnabled())
                    drill->AI()->SetGUID(target->GetGUID(), GUID_FOLLOW_TARGET);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_iron_juggernaut_borer_drill::HandleHit, EFFECT_1, SPELL_EFFECT_PERSISTENT_AREA_AURA);
    }
};

// 144315 - Mortar Blast (cast by the Top Cannon)
class spell_iron_juggernaut_mortar_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MORTAR_BLAST_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit()->GetPosition(), SPELL_MORTAR_BLAST_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_iron_juggernaut_mortar_blast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_iron_juggernaut_mortar_blast::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 144554 - Mortar Barrage (on the Top Cannon)
class spell_iron_juggernaut_mortar_barrage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MORTAR_BARRAGE_MISSILE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // The effect has no trigger spell: one missile at a random player per tick
        PreventDefaultAction();

        Creature* juggernaut = GetIronJuggernaut(GetTarget());
        if (!juggernaut || !juggernaut->IsAIEnabled())
            return;

        if (Unit* target = juggernaut->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            GetTarget()->CastSpell(target->GetPosition(), SPELL_MORTAR_BARRAGE_MISSILE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_iron_juggernaut_mortar_barrage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 144458 - Scatter Laser (cast by the Tail Gun)
class spell_iron_juggernaut_scatter_laser : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 count = GetCaster()->GetMap()->Is25ManRaid() ? SCATTER_LASER_COUNT_25 : SCATTER_LASER_COUNT_10;
        Trinity::Containers::RandomResize(targets, count);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_iron_juggernaut_scatter_laser::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_iron_juggernaut_scatter_laser::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 144673 - Crawler Mine
class spell_iron_juggernaut_crawler_mine : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CRAWLER_MINE_SUMMON });
    }

    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();
        for (Unit* target : SelectRangedFirst(GetCaster()->ToCreature(), MAX_CRAWLER_MINES))
            targets.push_back(target);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();

        Creature* caster = GetCaster()->ToCreature();
        if (caster->IsAIEnabled())
            caster->AI()->Talk(SAY_CRAWLER_MINE_TARGET, target);

        target->CastSpell(target, SPELL_CRAWLER_MINE_SUMMON, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_iron_juggernaut_crawler_mine::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_iron_juggernaut_crawler_mine::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 144718 - Detonation Sequence
class spell_iron_juggernaut_detonation_sequence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CRAWLER_MINE_BLAST });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* mine = GetTarget();
        mine->CastSpell(mine, SPELL_CRAWLER_MINE_BLAST, true);

        // The mine is spent once it blew up
        if (Creature* creature = mine->ToCreature())
        {
            creature->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            creature->DespawnOrUnsummon(1s);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_iron_juggernaut_detonation_sequence::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 144198 - Demolisher Cannon (cast by a Cannon)
class spell_iron_juggernaut_demolisher_cannons : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEMOLISHER_CANNONS_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();

        Creature* juggernaut = GetIronJuggernaut(GetCaster());
        if (!juggernaut)
            return;

        uint32 count = juggernaut->GetMap()->Is25ManRaid() ? DEMOLISHER_CANNONS_COUNT_25 : DEMOLISHER_CANNONS_COUNT_10;
        for (Unit* target : SelectRangedFirst(juggernaut, count))
            targets.push_back(target);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit()->GetPosition(), SPELL_DEMOLISHER_CANNONS_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_iron_juggernaut_demolisher_cannons::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_iron_juggernaut_demolisher_cannons::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 144492 - Explosive Tar (on the boss)
class spell_iron_juggernaut_explosive_tar : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXPLOSIVE_TAR_MISSILE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // The effect has no trigger spell: one tar missile per tick, at a ranged player or a random spot near the boss
        PreventDefaultAction();

        Creature* juggernaut = GetTarget()->ToCreature();
        if (!juggernaut || !juggernaut->IsAIEnabled())
            return;

        Position pos;
        if (Unit* target = juggernaut->AI()->SelectTarget(SelectTargetMethod::Random, 0, -RANGED_TARGET_DIST, true))
            pos = target->GetPosition();
        else
            pos = juggernaut->GetRandomNearPosition(EXPLOSIVE_TAR_RANDOM_RADIUS);

        juggernaut->CastSpell(pos, SPELL_EXPLOSIVE_TAR_MISSILE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_iron_juggernaut_explosive_tar::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 144918 - Cutter Laser
// 144498 - Explosive Tar
// The damage stops once the player is away from the Cutter Laser / Explosive Tar that applied it
class spell_iron_juggernaut_proximity_damage : public AuraScript
{
public:
    spell_iron_juggernaut_proximity_damage(uint32 sourceEntry, float radius) : _sourceEntry(sourceEntry), _radius(radius) { }

private:
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (!GetTarget()->FindNearestCreature(_sourceEntry, _radius))
        {
            PreventDefaultAction();
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_iron_juggernaut_proximity_damage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

    uint32 _sourceEntry;
    float _radius;
};

// 144356 - Ricochet
class spell_iron_juggernaut_ricochet : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    void HandleAreaTrigger(SpellEffIndex effIndex)
    {
        // The thrown sawblade creature carries the areatrigger and does the damage
        PreventHitDefaultEffect(effIndex);

        Creature* caster = GetCaster()->ToCreature();
        caster->SummonCreature(NPC_SAWBLADE_RICOCHET, GetClawPosition(caster, true), TEMPSUMMON_TIMED_DESPAWN, 11s);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_iron_juggernaut_ricochet::HandleAreaTrigger, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

// 144221 / 144220 - Borer Drill (areatrigger 1110)
struct at_iron_juggernaut_borer_drill : public AreaTriggerAI
{
    explicit at_iron_juggernaut_borer_drill(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer() || unit->HasAura(SPELL_BORER_DRILL_DAMAGE))
            return;

        if (Unit* caster = at->GetCaster())
            caster->AddAura(SPELL_BORER_DRILL_DAMAGE, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_BORER_DRILL_DAMAGE);
    }
};

void AddSC_boss_iron_juggernaut()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_iron_juggernaut);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_cannon);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_borer_drill);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_cutter_laser);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_crawler_mine_dummy);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_crawler_mine);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_explosive_tar);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_iron_juggernaut_sawblade_ricochet);

    RegisterSpellScript(spell_iron_juggernaut_borer_drill);
    RegisterSpellScript(spell_iron_juggernaut_mortar_blast);
    RegisterSpellScript(spell_iron_juggernaut_mortar_barrage);
    RegisterSpellScript(spell_iron_juggernaut_scatter_laser);
    RegisterSpellScript(spell_iron_juggernaut_crawler_mine);
    RegisterSpellScript(spell_iron_juggernaut_detonation_sequence);
    RegisterSpellScript(spell_iron_juggernaut_demolisher_cannons);
    RegisterSpellScript(spell_iron_juggernaut_explosive_tar);
    // One yard of tolerance over the radius the aura is applied in
    RegisterSpellScriptWithArgs(spell_iron_juggernaut_proximity_damage, "spell_iron_juggernaut_cutter_laser_damage", uint32(NPC_CUTTER_LASER),
        CUTTER_LASER_RADIUS + 1.0f);
    RegisterSpellScriptWithArgs(spell_iron_juggernaut_proximity_damage, "spell_iron_juggernaut_explosive_tar_damage", uint32(NPC_EXPLOSIVE_TAR),
        EXPLOSIVE_TAR_RADIUS + 1.0f);
    RegisterSpellScript(spell_iron_juggernaut_ricochet);

    RegisterAreaTriggerAI(at_iron_juggernaut_borer_drill);
}
