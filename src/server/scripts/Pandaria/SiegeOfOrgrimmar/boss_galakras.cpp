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

// Siege of Orgrimmar - Gates of Retribution: Galakras, Warlord Zaela, the tower defenders, the anti-air turrets and the
// adds Galakras calls in waves. The faction leaders who start the encounter are in siege_of_orgrimmar_part_2.cpp.

#include "ScriptMgr.h"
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
#include "Random.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "siege_of_orgrimmar.h"

#include <set>
#include <vector>

enum GalakrasZaelaTexts
{
    SAY_ZAELA_AGGRO                 = 0,
    SAY_ZAELA_WAVE                  = 1,
    SAY_ZAELA_TOWER_BREACHED        = 2,
    SAY_ZAELA_DEMOLISHER            = 3,
    SAY_ZAELA_FIRST_INTRO           = 4,
    SAY_ZAELA_SECOND_INTRO          = 5,
    SAY_ZAELA_SHOT_DOWN             = 6
};

enum GalakrasSpells
{
    // Towers
    SPELL_IN_A_TOWER                        = 147317,
    SPELL_TOWER_STRENGTH                    = 148120,

    // Kor'kron Elite Sniper
    SPELL_SNIPED                            = 146743,

    // Anti-Air Turret
    SPELL_ANTI_AIR_CANNON_AURA              = 147514, // two stacks bring Galakras down

    // Master Cannoneer Dagryn
    SPELL_SHOOT                             = 146773,
    SPELL_MUZZLE_SPRAY                      = 147825,

    // Lieutenant Krugruk
    SPELL_THUNDER_CLAP                      = 147683,
    SPELL_ARCING_SMASH                      = 147688,

    // Dragonmaw Flameslinger
    SPELL_FLAME_ARROWS                      = 146763,
    SPELL_FLAME_ARROWS_PERIODIC             = 146765,

    // High Enforcer Thranok
    SPELL_CRUSHERS_CALL_AOE                 = 146769,
    SPELL_CRUSHERS_CALL_JUMP                = 146780,
    SPELL_SHATTERING_CLEAVE                 = 146849,
    SPELL_SKULL_CRACKER                     = 146848,

    // Korgra the Snake
    SPELL_CURSE_OF_VENOM                    = 147711,
    SPELL_POISON_TIPPED_BLADES              = 146902,
    SPELL_VENOM_BOLT_VOLLEY                 = 147713,

    // Dragonmaw Bonecrusher
    SPELL_SHATTERING_ROAR                   = 147204,

    // Dragonmaw Ebon Stalker
    SPELL_SHADOW_ASSAULT                    = 146868,
    SPELL_SHADOW_STALK                      = 146864,

    // Dragonmaw Flagbearer
    SPELL_DRAGONMAW_FLAGBEARER              = 145232,
    SPELL_WAR_BANNER_SUMMON                 = 146736,
    SPELL_WAR_BANNER_AURA                   = 146735,

    // Dragonmaw Grunts
    SPELL_THROW_AXE                         = 147669,
    SPELL_DRAGONS_CLEAVE                    = 148025,

    // Dragonmaw Proto-Drake
    SPELL_FLAME_BREATH                      = 146776,

    // Dragonmaw Tidal Shaman
    SPELL_CHAIN_HEAL                        = 146757,
    SPELL_HEALING_TIDE_TOTEM                = 146753,
    SPELL_HEALING_TIDE_AURA                 = 146725,
    SPELL_TIDAL_WAVE_AOE                    = 148522,
    SPELL_TIDAL_WAVE_DUMMY                  = 148519,
    SPELL_TIDAL_WAVE_DMG                    = 147820,

    // Galakras
    SPELL_PULSING_FLAMES                    = 147042,
    SPELL_FLAMES_OF_GALAKROND               = 147068, // 5 s mark on the target, its tick launches the fireball
    SPELL_FLAMES_OF_GALAKROND_AREATRIGGER   = 146991,
    SPELL_FLAMES_OF_GALAKROND_DMG           = 146992,
    SPELL_FLAMES_OF_GALAKROND_PERIODIC      = 147029,

    // Kor'kron Demolisher
    SPELL_BOMBARD_DMG                       = 148311
};

enum GalakrasCreatures
{
    NPC_KORKRON_ELITE_SNIPER    = 72261,
    NPC_ANTI_AIR_TURRET         = 72408,
    NPC_MASTER_CANNONEER_DAGRYN = 72356,
    NPC_LIEUTENANT_KRUGRUK      = 72357,
    NPC_HIGH_ENFORCER_THRANOK   = 72355,
    NPC_KORGRA_THE_SNAKE        = 72456,
    NPC_DRAGONMAW_FLAMESLINGER  = 72353,
    NPC_DRAGONMAW_BONECRUSHER   = 72945,
    NPC_DRAGONMAW_EBON_STALKER  = 72352,
    NPC_DRAGONMAW_FLAGBEARER    = 72942,
    NPC_DRAGONMAW_GRUNT         = 72941, // called by Galakras
    NPC_DRAGONMAW_GRUNT_TOWER   = 73530, // tower defender
    NPC_DRAGONMAW_PROTO_DRAKE   = 72943,
    NPC_DRAGONMAW_TIDAL_SHAMAN  = 72958,
    NPC_KORKRON_DEMOLISHER      = 72947,

    NPC_TOWER_LEFT              = 73565,
    NPC_TOWER_RIGHT             = 73628
};

enum GalakrasEvents
{
    // Galakras
    EVENT_WAVE                  = 1,
    EVENT_SPAWN_DEMOLISHER_LEFT,
    EVENT_SPAWN_DEMOLISHER_RIGHT,
    EVENT_FALL,
    EVENT_LANDED,
    EVENT_PULSING_FLAMES,
    EVENT_FLAMES_OF_GALAKROND,

    // Adds
    EVENT_SNIPE,
    EVENT_SHOOT,
    EVENT_MUZZLE_SPRAY,
    EVENT_THUNDER_CLAP,
    EVENT_ARCING_SMASH,
    EVENT_FLAME_ARROWS,
    EVENT_CRUSHERS_CALL,
    EVENT_SHATTERING_CLEAVE,
    EVENT_SKULL_CRACKER,
    EVENT_POISON_TIPPED_BLADES,
    EVENT_VENOM_BOLT_VOLLEY,
    EVENT_SHATTERING_ROAR,
    EVENT_SHADOW_STALK,
    EVENT_SHADOW_ASSAULT,
    EVENT_WAR_BANNER,
    EVENT_BANNER_PULSE,
    EVENT_BANNER_EXPIRE,
    EVENT_THROW_AXE,
    EVENT_DRAGONS_CLEAVE,
    EVENT_FLAME_BREATH,
    EVENT_CHAIN_HEAL,
    EVENT_HEALING_TIDE_TOTEM,
    EVENT_TIDAL_WAVE,
    EVENT_MOVE_TO_ATTACK,
    EVENT_BOMBARD,
    EVENT_CHECK_PLAYERS_IN_TOWER
};

enum GalakrasActions
{
    ACTION_GALAKRAS_DOWN        = 1,
    ACTION_TOWER_DEFENDER_DIED,
    ACTION_ENABLE_TURRET
};

enum GalakrasData
{
    DATA_TOWER_SIDE             = 1, // set on a summon: which tower it belongs to (GalakrasTowerSide)
    DATA_TOWER_DEFENDER_DIED,        // Galakras: a defender of tower <value> died
    DATA_TOWER_ALL_DEFENDERS_DIED,   // Galakras: tower <value> has no defender left
    DATA_DEFENDERS_LEFT,             // tower: defenders still alive
    DATA_FLAMES_OF_GALAKROND_TARGET  // Galakras: target of the next Flames of Galakrond fireball (GUID)
};

enum GalakrasTowerSide : uint8
{
    TOWER_NONE                  = 0,
    TOWER_LEFT                  = 1,
    TOWER_RIGHT                 = 2
};

enum GalakrasMisc
{
    FIRST_BOSS_WAVE             = 3,
    FIRST_TOWER_WAVE            = 4,
    SECOND_BOSS_WAVE            = 6,
    SECOND_TOWER_WAVE           = 8,

    TOWER_ADDS_COUNT            = 8,
    TOWER_DEFENDERS_COUNT       = TOWER_ADDS_COUNT - 1, // every tower add but the Tower itself

    ANTI_AIR_CANNON_HITS        = 2,

    POINT_DEMOLISHER_ATTACK     = 1,
    POINT_GALAKRAS_FALL         = 2,

    // AreaTriggerCreateProperties id from the SPELL_EFFECT_CREATE_AREATRIGGER effect of 146991
    AT_FLAMES_OF_GALAKROND      = 1265,

    // The reference lowers the explosion by fixed 5.4 amounts (100000, 200000 on heroic, per player the fireball passed
    // through; below 100000 it rolls 50000-100000). Those amounts are kept as fractions of the 5.4 base damage of 146992
    // (the difficulty-0 value in SpellEffect.csv) so they scale with the 7.3.5 per-difficulty values.
    FLAMES_REFERENCE_BASE_DAMAGE = 584999,
    FLAMES_REFERENCE_REDUCTION   = 100000,
    FLAMES_REFERENCE_MIN_DAMAGE  = 100000
};

namespace
{
struct GalakrasTowerAdd
{
    uint32 Entry;
    Position Pos;
};

Position const TurretPos[2] =
{
    { 1372.11f, -4851.76f, 72.05f, 5.48f }, // left
    { 1457.19f, -4818.57f, 68.80f, 4.30f }  // right
};

GalakrasTowerAdd const LeftTowerAdds[TOWER_ADDS_COUNT] =
{
    { NPC_LIEUTENANT_KRUGRUK,     { 1363.26f, -4843.40f, 71.82f, 2.38f } },
    { NPC_DRAGONMAW_FLAMESLINGER, { 1381.14f, -4840.58f, 71.61f, 5.67f } },
    { NPC_DRAGONMAW_FLAMESLINGER, { 1376.99f, -4846.52f, 71.77f, 5.70f } },
    { NPC_DRAGONMAW_FLAMESLINGER, { 1364.22f, -4856.67f, 71.51f, 5.31f } },
    { NPC_DRAGONMAW_GRUNT_TOWER,  { 1363.53f, -4837.55f, 33.08f, 5.48f } },
    { NPC_DRAGONMAW_GRUNT_TOWER,  { 1360.16f, -4840.86f, 33.06f, 5.48f } },
    { NPC_DRAGONMAW_FLAMESLINGER, { 1359.52f, -4835.97f, 33.11f, 5.48f } },
    { NPC_TOWER_LEFT,             { 1361.79f, -4837.99f, 33.08f, 5.47f } }
};

GalakrasTowerAdd const RightTowerAdds[TOWER_ADDS_COUNT] =
{
    { NPC_MASTER_CANNONEER_DAGRYN, { 1461.62f, -4807.18f, 68.47f, 1.26f } },
    { NPC_DRAGONMAW_FLAMESLINGER,  { 1450.27f, -4815.10f, 68.39f, 4.12f } },
    { NPC_DRAGONMAW_FLAMESLINGER,  { 1465.98f, -4822.74f, 68.32f, 4.25f } },
    { NPC_DRAGONMAW_FLAMESLINGER,  { 1462.31f, -4822.44f, 68.52f, 4.25f } },
    { NPC_DRAGONMAW_GRUNT_TOWER,   { 1459.45f, -4804.19f, 29.68f, 4.36f } },
    { NPC_DRAGONMAW_GRUNT_TOWER,   { 1463.44f, -4805.61f, 29.67f, 4.36f } },
    { NPC_DRAGONMAW_FLAMESLINGER,  { 1462.74f, -4800.81f, 29.68f, 4.36f } },
    { NPC_TOWER_RIGHT,             { 1462.65f, -4804.30f, 29.68f, 4.40f } }
};

Position const AddsSpawnPos = { 1407.03f, -4815.50f, 21.13f, 5.07f };

// Where the demolishers stop, facing the left / right tower
Position const DemolisherAttackPos[2] =
{
    { 1409.67f, -4820.75f, 19.98f, 3.52f },
    { 1409.67f, -4820.75f, 19.98f, 0.27f }
};

// What they bombard: the tower bases
Position const DemolisherTargetPos[2] =
{
    { 1361.79f, -4837.99f, 33.08f, 5.47f },
    { 1462.65f, -4804.30f, 29.68f, 4.40f }
};

Position const GalakrasFallPos = { 1408.86f, -4814.65f, 21.14f, 4.93f };

// Every Dragonmaw the War Banner empowers
uint32 const WarBannerEntries[] =
{
    NPC_MASTER_CANNONEER_DAGRYN, NPC_LIEUTENANT_KRUGRUK, NPC_HIGH_ENFORCER_THRANOK, NPC_KORGRA_THE_SNAKE,
    NPC_DRAGONMAW_FLAMESLINGER, NPC_DRAGONMAW_BONECRUSHER, NPC_DRAGONMAW_EBON_STALKER, NPC_DRAGONMAW_FLAGBEARER,
    NPC_DRAGONMAW_GRUNT, NPC_DRAGONMAW_GRUNT_TOWER, NPC_DRAGONMAW_PROTO_DRAKE, NPC_DRAGONMAW_TIDAL_SHAMAN
};

uint8 TowerIndex(uint32 side)
{
    return side == TOWER_RIGHT ? 1 : 0;
}

Creature* GetGalakras(WorldObject const* searcher)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        return instance->GetCreature(DATA_GALAKRAS);

    return nullptr;
}

bool HasAreaTriggerData(uint32 createPropertiesId)
{
    return sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = createPropertiesId, .IsCustom = false }) != nullptr;
}
}

// 72249 - Galakras
struct boss_galakras : public BossAI
{
    boss_galakras(Creature* creature) : BossAI(creature, DATA_GALAKRAS), _waveCounter(0), _isDown(false)
    {
        me->setActive(true);
        me->SetBoundingRadius(15.0f);
        me->SetCombatReach(15.0f);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        SpawnZaela();
    }

    void Reset() override
    {
        _Reset();

        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(true);

        RemoveEncounterAuras();

        _waveCounter = 0;
        _isDown = false;
        _flamesTargetGuid.Clear();
        for (uint8 i = 0; i < 2; ++i)
        {
            _towerGuids[i].Clear();
            _turretGuids[i].Clear();
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        if (instance->GetBossState(DATA_GALAKRAS) != IN_PROGRESS) // evaded: required bosses not done
            return;

        SpawnTurrets();
        ZaelaTalk(SAY_ZAELA_AGGRO);

        events.ScheduleEvent(EVENT_WAVE, 5s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_GALAKRAS:
                if (!me->IsEngaged())
                    DoZoneInCombat();
                break;
            case ACTION_GALAKRAS_DOWN:
                ShotDown();
                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (data != TOWER_LEFT && data != TOWER_RIGHT)
            return;

        uint8 index = TowerIndex(data);
        switch (type)
        {
            case DATA_TOWER_DEFENDER_DIED:
                if (Creature* tower = ObjectAccessor::GetCreature(*me, _towerGuids[index]))
                    if (tower->IsAIEnabled())
                        tower->AI()->DoAction(ACTION_TOWER_DEFENDER_DIED);
                break;
            case DATA_TOWER_ALL_DEFENDERS_DIED:
                ZaelaTalk(SAY_ZAELA_TOWER_BREACHED);
                if (Creature* turret = ObjectAccessor::GetCreature(*me, _turretGuids[index]))
                    if (turret->IsAIEnabled())
                        turret->AI()->DoAction(ACTION_ENABLE_TURRET);
                break;
            default:
                break;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type == DATA_FLAMES_OF_GALAKROND_TARGET)
            _flamesTargetGuid = guid;
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_FLAMES_OF_GALAKROND_TARGET)
            return _flamesTargetGuid;

        return ObjectGuid::Empty;
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SetData(DATA_RESET_GALAKRAS, DONE);
        RemoveEncounterAuras();
        me->RemoveAllAreaTriggers();
        summons.DespawnAll();
        _DespawnAtEvade(15s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        me->RemoveAllAreaTriggers();
        RemoveEncounterAuras();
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
                case EVENT_WAVE:
                    ProcessWave(++_waveCounter);
                    events.Repeat(55s);
                    break;
                case EVENT_SPAWN_DEMOLISHER_LEFT:
                    SpawnDemolisher(TOWER_LEFT);
                    break;
                case EVENT_SPAWN_DEMOLISHER_RIGHT:
                    SpawnDemolisher(TOWER_RIGHT);
                    break;
                case EVENT_FALL:
                    me->GetMotionMaster()->LaunchMoveSpline([](Movement::MoveSplineInit& init)
                    {
                        init.MoveTo(GalakrasFallPos.GetPositionX(), GalakrasFallPos.GetPositionY(), GalakrasFallPos.GetPositionZ(), false);
                        init.SetFall();
                    }, POINT_GALAKRAS_FALL, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
                    events.ScheduleEvent(EVENT_LANDED, 4s);
                    break;
                case EVENT_LANDED:
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetImmuneToPC(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_PULSING_FLAMES, 39s);
                    events.ScheduleEvent(EVENT_FLAMES_OF_GALAKROND, 8s);
                    break;
                case EVENT_PULSING_FLAMES:
                    DoCastSelf(SPELL_PULSING_FLAMES);
                    events.Repeat(25s);
                    break;
                case EVENT_FLAMES_OF_GALAKROND:
                {
                    // Anyone but the tank when possible
                    Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true);
                    if (!target)
                        target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
                    if (target)
                        DoCast(target, SPELL_FLAMES_OF_GALAKROND);
                    events.Repeat(6s);
                    break;
                }
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void RemoveEncounterAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_IN_A_TOWER);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TOWER_STRENGTH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FLAMES_OF_GALAKROND);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FLAMES_OF_GALAKROND_PERIODIC);
    }

    // Zaela rides Galakras until he is shot down; she has no static spawn.
    void SpawnZaela()
    {
        if (instance->GetBossState(DATA_GALAKRAS) == DONE || instance->GetCreature(DATA_WARLORD_ZAELA))
            return;

        if (Creature* zaela = me->SummonCreature(NPC_WARLORD_ZAELA, me->GetPosition()))
        {
            zaela->SetDisableGravity(true);
            zaela->EnterVehicle(me);
        }
    }

    void ZaelaTalk(uint8 textId)
    {
        if (Creature* zaela = instance->GetCreature(DATA_WARLORD_ZAELA))
            if (zaela->IsAIEnabled())
                zaela->AI()->Talk(textId);
    }

    void SpawnTurrets()
    {
        for (uint8 i = 0; i < 2; ++i)
        {
            if (Creature* turret = me->SummonCreature(NPC_ANTI_AIR_TURRET, TurretPos[i]))
                _turretGuids[i] = turret->GetGUID();
        }
    }

    void SpawnTowerAdds(uint32 side)
    {
        GalakrasTowerAdd const* adds = side == TOWER_LEFT ? LeftTowerAdds : RightTowerAdds;
        for (uint8 i = 0; i < TOWER_ADDS_COUNT; ++i)
        {
            Creature* add = me->SummonCreature(adds[i].Entry, adds[i].Pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
            if (!add)
                continue;

            if (add->GetEntry() == NPC_TOWER_LEFT || add->GetEntry() == NPC_TOWER_RIGHT)
                _towerGuids[TowerIndex(side)] = add->GetGUID();

            if (add->IsAIEnabled())
                add->AI()->SetData(DATA_TOWER_SIDE, side);
        }
    }

    void SpawnDemolisher(uint32 side)
    {
        ZaelaTalk(SAY_ZAELA_DEMOLISHER);

        if (Creature* demolisher = me->SummonCreature(NPC_KORKRON_DEMOLISHER, AddsSpawnPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s))
        {
            if (demolisher->IsAIEnabled())
                demolisher->AI()->SetData(DATA_TOWER_SIDE, side);
            DoZoneInCombat(demolisher);
        }
    }

    void ProcessWave(uint32 wave)
    {
        if (wave == FIRST_TOWER_WAVE || wave == SECOND_TOWER_WAVE)
        {
            uint32 side = wave == FIRST_TOWER_WAVE ? TOWER_LEFT : TOWER_RIGHT;
            SpawnTowerAdds(side);
            events.ScheduleEvent(side == TOWER_LEFT ? EVENT_SPAWN_DEMOLISHER_LEFT : EVENT_SPAWN_DEMOLISHER_RIGHT, 20s);
        }

        std::vector<uint32> entries;
        if (wave == FIRST_BOSS_WAVE)
        {
            entries = { NPC_KORGRA_THE_SNAKE, NPC_DRAGONMAW_EBON_STALKER, NPC_DRAGONMAW_EBON_STALKER };
        }
        else if (wave == SECOND_BOSS_WAVE)
        {
            entries = { NPC_HIGH_ENFORCER_THRANOK, NPC_DRAGONMAW_TIDAL_SHAMAN, NPC_DRAGONMAW_FLAGBEARER, NPC_DRAGONMAW_GRUNT };
        }
        else
        {
            if (roll_chance_i(50))
                entries.push_back(NPC_DRAGONMAW_BONECRUSHER);
            if (roll_chance_i(50))
                entries.push_back(NPC_DRAGONMAW_TIDAL_SHAMAN);
            if (roll_chance_i(50))
                entries.insert(entries.end(), 2, NPC_DRAGONMAW_FLAMESLINGER);
            if (roll_chance_i(50))
                entries.push_back(NPC_DRAGONMAW_FLAGBEARER);
            entries.insert(entries.end(), urand(1, 3), NPC_DRAGONMAW_GRUNT);
        }

        ZaelaTalk(SAY_ZAELA_WAVE);

        for (uint32 entry : entries)
        {
            Creature* add = me->SummonCreature(entry, AddsSpawnPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
            if (!add)
                continue;

            // The Flameslinger AI is a defensive tower defender; the ones Galakras calls attack
            add->SetReactState(REACT_AGGRESSIVE);
            DoZoneInCombat(add);
        }
    }

    void ShotDown()
    {
        if (_isDown)
            return;

        _isDown = true;

        me->SetCanFly(false);
        me->SetDisableGravity(false);

        events.CancelEvent(EVENT_WAVE);

        // Turrets switch off, Zaela falls; the waves stop
        summons.DoAction(ACTION_GALAKRAS_DOWN, DummyEntryCheckPredicate());

        events.ScheduleEvent(EVENT_FALL, 4s);
    }

    uint32 _waveCounter;
    bool _isDown;
    ObjectGuid _flamesTargetGuid;
    ObjectGuid _towerGuids[2];
    ObjectGuid _turretGuids[2];
};

// 72248 - Warlord Zaela (summoned by Galakras, rides him)
struct npc_galakras_warlord_zaela : public ScriptedAI
{
    npc_galakras_warlord_zaela(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FIRST_INTRO_GALAKRAS:
                Talk(SAY_ZAELA_FIRST_INTRO);
                break;
            case ACTION_SECOND_INTRO_GALAKRAS:
                Talk(SAY_ZAELA_SECOND_INTRO);
                break;
            case ACTION_GALAKRAS_DOWN:
                Talk(SAY_ZAELA_SHOT_DOWN);
                me->DespawnOrUnsummon(1s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72261 - Kor'kron Elite Sniper: shoots the nearest player in range until Galakras is dead
struct npc_galakras_korkron_elite_sniper : public ScriptedAI
{
    npc_galakras_korkron_elite_sniper(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->setActive(true);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SNIPE, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_SNIPE)
        {
            if (!_instance || _instance->GetBossState(DATA_GALAKRAS) != DONE)
                if (Player* player = SelectNearestShootablePlayer())
                    DoCast(player, SPELL_SNIPED);

            _events.Repeat(3s);
        }
    }

private:
    Player* SelectNearestShootablePlayer() const
    {
        Player* nearest = nullptr;
        float nearestDist = 100.0f;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || !player->IsAlive() || player->IsGameMaster())
                continue;

            float dist = me->GetDistance(player);
            if (dist <= nearestDist)
            {
                nearest = player;
                nearestDist = dist;
            }
        }

        return nearest;
    }

    InstanceScript* _instance;
    EventMap _events;
};

// Base of the tower defenders: tells Galakras when they die
struct npc_galakras_tower_defender : public ScriptedAI
{
    npc_galakras_tower_defender(Creature* creature) : ScriptedAI(creature), _side(TOWER_NONE)
    {
        me->setActive(true);
        me->SetReactState(REACT_DEFENSIVE);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_TOWER_SIDE)
            _side = data;
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();

        if (_side == TOWER_NONE)
            return;

        if (Creature* galakras = GetGalakras(me))
            if (galakras->IsAIEnabled())
                galakras->AI()->SetData(DATA_TOWER_DEFENDER_DIED, _side);
    }

protected:
    uint32 _side;
    EventMap _events;
};

// 72356 - Master Cannoneer Dagryn (right tower)
struct npc_galakras_master_cannoneer_dagryn : public npc_galakras_tower_defender
{
    npc_galakras_master_cannoneer_dagryn(Creature* creature) : npc_galakras_tower_defender(creature)
    {
        SetCombatMovement(false);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHOOT, 1s);
        _events.ScheduleEvent(EVENT_MUZZLE_SPRAY, 5s, 10s);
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
                case EVENT_SHOOT:
                    DoCastVictim(SPELL_SHOOT);
                    _events.Repeat(1500ms);
                    break;
                case EVENT_MUZZLE_SPRAY:
                    DoCastVictim(SPELL_MUZZLE_SPRAY);
                    _events.Repeat(25s, 30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 72357 - Lieutenant Krugruk (left tower)
struct npc_galakras_lieutenant_krugruk : public npc_galakras_tower_defender
{
    npc_galakras_lieutenant_krugruk(Creature* creature) : npc_galakras_tower_defender(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_THUNDER_CLAP, 4s, 5s);
        _events.ScheduleEvent(EVENT_ARCING_SMASH, 10s, 12s);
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
                case EVENT_THUNDER_CLAP:
                    DoCastAOE(SPELL_THUNDER_CLAP);
                    _events.Repeat(10s, 11s);
                    break;
                case EVENT_ARCING_SMASH:
                    DoCastVictim(SPELL_ARCING_SMASH);
                    _events.Repeat(25s, 30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 72353 - Dragonmaw Flameslinger: tower defender, also called by Galakras
struct npc_galakras_dragonmaw_flameslinger : public npc_galakras_tower_defender
{
    npc_galakras_dragonmaw_flameslinger(Creature* creature) : npc_galakras_tower_defender(creature)
    {
        SetCombatMovement(false);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FLAME_ARROWS, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_FLAME_ARROWS)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                DoCast(target, SPELL_FLAME_ARROWS);
            _events.Repeat(4s, 5s);
        }
    }
};

// 73530 - Dragonmaw Grunt (tower defender)
struct npc_galakras_dragonmaw_grunt_tower : public npc_galakras_tower_defender
{
    npc_galakras_dragonmaw_grunt_tower(Creature* creature) : npc_galakras_tower_defender(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_DRAGONS_CLEAVE, 5s, 8s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_DRAGONS_CLEAVE)
        {
            DoCastVictim(SPELL_DRAGONS_CLEAVE);
            _events.Repeat(12s, 15s);
        }
    }
};

// 72355 - High Enforcer Thranok
struct npc_galakras_high_enforcer_thranok : public ScriptedAI
{
    npc_galakras_high_enforcer_thranok(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CRUSHERS_CALL, 10s, 12s);
        _events.ScheduleEvent(EVENT_SHATTERING_CLEAVE, 7500ms);
        _events.ScheduleEvent(EVENT_SKULL_CRACKER, 25s, 30s);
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
                case EVENT_CRUSHERS_CALL:
                    DoCastAOE(SPELL_CRUSHERS_CALL_AOE);
                    _events.Repeat(20s, 30s);
                    break;
                case EVENT_SHATTERING_CLEAVE:
                    DoCastVictim(SPELL_SHATTERING_CLEAVE);
                    _events.Repeat(7500ms);
                    break;
                case EVENT_SKULL_CRACKER:
                    DoCastSelf(SPELL_SKULL_CRACKER);
                    _events.Repeat(30s);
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

// 72456 - Korgra the Snake
struct npc_galakras_korgra_the_snake : public ScriptedAI
{
    npc_galakras_korgra_the_snake(Creature* creature) : ScriptedAI(creature), _curseOfVenomDone(false)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
        _curseOfVenomDone = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_POISON_TIPPED_BLADES, 3s, 5s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_curseOfVenomDone || !me->HealthBelowPctDamaged(50, damage))
            return;

        // At half health she turns into a snake and only casts Venom Bolt Volley
        _curseOfVenomDone = true;
        _events.CancelEvent(EVENT_POISON_TIPPED_BLADES);
        _events.ScheduleEvent(EVENT_VENOM_BOLT_VOLLEY, 2s, 3s);
        DoCastSelf(SPELL_CURSE_OF_VENOM);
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
                case EVENT_POISON_TIPPED_BLADES:
                    DoCastVictim(SPELL_POISON_TIPPED_BLADES);
                    _events.Repeat(18s, 22s);
                    break;
                case EVENT_VENOM_BOLT_VOLLEY:
                    DoCastAOE(SPELL_VENOM_BOLT_VOLLEY);
                    _events.Repeat(10s);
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
    bool _curseOfVenomDone;
};

// 72945 - Dragonmaw Bonecrusher
struct npc_galakras_dragonmaw_bonecrusher : public ScriptedAI
{
    npc_galakras_dragonmaw_bonecrusher(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHATTERING_ROAR, 5s, 8s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_SHATTERING_ROAR)
        {
            DoCastAOE(SPELL_SHATTERING_ROAR);
            _events.Repeat(10s, 15s);
        }
    }

private:
    EventMap _events;
};

// 72352 - Dragonmaw Ebon Stalker: steps behind a random player, then strikes in a cone
struct npc_galakras_dragonmaw_ebon_stalker : public ScriptedAI
{
    npc_galakras_dragonmaw_ebon_stalker(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHADOW_STALK, 5s, 12s);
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
                case EVENT_SHADOW_STALK:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_SHADOW_STALK);
                    _events.ScheduleEvent(EVENT_SHADOW_ASSAULT, 500ms);
                    _events.Repeat(15s, 20s);
                    break;
                case EVENT_SHADOW_ASSAULT:
                    DoCastVictim(SPELL_SHADOW_ASSAULT);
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

// 72942 - Dragonmaw Flagbearer
struct npc_galakras_dragonmaw_flagbearer : public ScriptedAI
{
    npc_galakras_dragonmaw_flagbearer(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
        if (!me->HasAura(SPELL_DRAGONMAW_FLAGBEARER))
            DoCastSelf(SPELL_DRAGONMAW_FLAGBEARER, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_WAR_BANNER, 7s, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_WAR_BANNER)
            DoCastSelf(SPELL_WAR_BANNER_SUMMON);
    }

private:
    EventMap _events;
};

// 73088 - Dragonmaw War Banner: empowers the Dragonmaw within 20 yards for 10 seconds
struct npc_galakras_war_banner : public ScriptedAI
{
    npc_galakras_war_banner(Creature* creature) : ScriptedAI(creature), _active(true)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_BANNER_PULSE, 1s);
        _events.ScheduleEvent(EVENT_BANNER_EXPIRE, 10s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        StopEmpowering();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_active)
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BANNER_PULSE:
                    Pulse();
                    _events.Repeat(4s);
                    break;
                case EVENT_BANNER_EXPIRE:
                    StopEmpowering();
                    return;
                default:
                    break;
            }
        }
    }

private:
    void Pulse()
    {
        for (uint32 entry : WarBannerEntries)
        {
            std::list<Creature*> creatures;
            me->GetCreatureListWithEntryInGrid(creatures, entry, 20.0f);
            for (Creature* creature : creatures)
                if (creature->IsAlive() && _empowered.insert(creature->GetGUID()).second)
                    creature->AddAura(SPELL_WAR_BANNER_AURA, creature);
        }

        for (auto itr = _empowered.begin(); itr != _empowered.end();)
        {
            Creature* creature = ObjectAccessor::GetCreature(*me, *itr);
            if (!creature)
            {
                itr = _empowered.erase(itr);
                continue;
            }

            if (!creature->IsAlive() || me->GetDistance(creature) > 20.0f)
            {
                creature->RemoveAurasDueToSpell(SPELL_WAR_BANNER_AURA);
                itr = _empowered.erase(itr);
                continue;
            }

            ++itr;
        }
    }

    void StopEmpowering()
    {
        _active = false;
        _events.Reset();

        for (ObjectGuid const& guid : _empowered)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                creature->RemoveAurasDueToSpell(SPELL_WAR_BANNER_AURA);

        _empowered.clear();
    }

    EventMap _events;
    std::set<ObjectGuid> _empowered;
    bool _active;
};

// 72941 - Dragonmaw Grunt (called by Galakras)
struct npc_galakras_dragonmaw_grunt : public ScriptedAI
{
    npc_galakras_dragonmaw_grunt(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_THROW_AXE, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_THROW_AXE)
        {
            DoCastVictim(SPELL_THROW_AXE);
            _events.Repeat(3500ms, 4100ms);
        }
    }

private:
    EventMap _events;
};

// 72943 - Dragonmaw Proto-Drake
struct npc_galakras_dragonmaw_proto_drake : public ScriptedAI
{
    npc_galakras_dragonmaw_proto_drake(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FLAME_BREATH, 5s, 8s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_FLAME_BREATH)
        {
            DoCastVictim(SPELL_FLAME_BREATH);
            _events.Repeat(12s, 15s);
        }
    }

private:
    EventMap _events;
};

// 72958 - Dragonmaw Tidal Shaman
struct npc_galakras_dragonmaw_tidal_shaman : public ScriptedAI
{
    npc_galakras_dragonmaw_tidal_shaman(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CHAIN_HEAL, 5s, 12s);
        _events.ScheduleEvent(EVENT_HEALING_TIDE_TOTEM, 10s, 20s);
        _events.ScheduleEvent(EVENT_TIDAL_WAVE, 1s);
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
                case EVENT_TIDAL_WAVE:
                    DoCastAOE(SPELL_TIDAL_WAVE_AOE);
                    _events.Repeat(2s);
                    break;
                case EVENT_HEALING_TIDE_TOTEM:
                    DoCastSelf(SPELL_HEALING_TIDE_TOTEM);
                    break;
                case EVENT_CHAIN_HEAL:
                    DoCastSelf(SPELL_CHAIN_HEAL);
                    _events.Repeat(10s, 15s);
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

// 73094 - Healing Tide Totem
struct npc_galakras_healing_tide_totem : public ScriptedAI
{
    npc_galakras_healing_tide_totem(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        if (!me->HasAura(SPELL_HEALING_TIDE_AURA))
            DoCastSelf(SPELL_HEALING_TIDE_AURA, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72408 - Anti-Air Turret: usable once its tower has no defender left; two hits bring Galakras down
struct npc_galakras_anti_air_turret : public ScriptedAI
{
    npc_galakras_anti_air_turret(Creature* creature) : ScriptedAI(creature), _enabled(false)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _enabled = false;
        _cooldown = false;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENABLE_TURRET:
                _enabled = true;
                me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                me->SetUninteractible(false);
                break;
            case ACTION_GALAKRAS_DOWN:
                _enabled = false;
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                me->SetUninteractible(true);
                if (Vehicle* vehicle = me->GetVehicleKit())
                    vehicle->RemoveAllPassengers();
                break;
            default:
                break;
        }
    }

    // The 5.4 turret is a vehicle aimed by the player (Anti-Air Cannon 146488 is a trajectory missile), but no 7.3.5 source
    // has its spell click or vehicle spells. As in the reference, a click fires the cannon at Galakras.
    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);

        if (!_enabled || _cooldown || !player->IsInCombat())
            return true;

        // A tower defender still standing next to the turret blocks it
        if (me->FindNearestCreature(NPC_LIEUTENANT_KRUGRUK, 10.0f) || me->FindNearestCreature(NPC_MASTER_CANNONEER_DAGRYN, 10.0f))
            return true;

        Creature* galakras = GetGalakras(me);
        if (!galakras || !galakras->IsAlive())
            return true;

        _cooldown = true;
        _scheduler.Schedule(4s, [this](TaskContext /*task*/)
        {
            _cooldown = false;
        });

        me->CastSpell(galakras->GetPosition(), SPELL_ANTI_AIR_CANNON_AURA, true);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    bool _enabled;
    bool _cooldown = false;
    TaskScheduler _scheduler;
};

// 73565, 73628 - Tower: buffs the players standing in it and counts its defenders
struct npc_galakras_tower : public npc_galakras_tower_defender
{
    npc_galakras_tower(Creature* creature) : npc_galakras_tower_defender(creature), _defendersLeft(TOWER_DEFENDERS_COUNT)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_CHECK_PLAYERS_IN_TOWER, 2s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_TOWER_DEFENDER_DIED || !_defendersLeft)
            return;

        if (--_defendersLeft)
            return;

        if (Creature* galakras = GetGalakras(me))
            if (galakras->IsAIEnabled())
                galakras->AI()->SetData(DATA_TOWER_ALL_DEFENDERS_DIED, _side);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_DEFENDERS_LEFT)
            return _defendersLeft;

        return 0;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CHECK_PLAYERS_IN_TOWER)
        {
            UpdatePlayersInTower();
            _events.Repeat(3s);
        }
    }

private:
    // "In the tower" is a 15-yard column around the tower base (2D distance), as in the reference
    void UpdatePlayersInTower()
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || !player->IsAlive() || me->GetExactDist2d(player) > 15.0f)
                continue;

            if (_playersInTower.insert(player->GetGUID()).second)
            {
                me->AddAura(SPELL_IN_A_TOWER, player);
                me->AddAura(SPELL_TOWER_STRENGTH, player);
            }
        }

        for (auto itr = _playersInTower.begin(); itr != _playersInTower.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, *itr);
            if (!player)
            {
                itr = _playersInTower.erase(itr);
                continue;
            }

            if (!player->IsAlive() || me->GetExactDist2d(player) > 15.0f)
            {
                player->RemoveAurasDueToSpell(SPELL_IN_A_TOWER, me->GetGUID());
                player->RemoveAurasDueToSpell(SPELL_TOWER_STRENGTH, me->GetGUID());
                itr = _playersInTower.erase(itr);
                continue;
            }

            ++itr;
        }
    }

    uint32 _defendersLeft;
    std::set<ObjectGuid> _playersInTower;
};

// 72947 - Kor'kron Demolisher: drives out after a tower is manned and bombards it
struct npc_galakras_korkron_demolisher : public ScriptedAI
{
    npc_galakras_korkron_demolisher(Creature* creature) : ScriptedAI(creature), _side(TOWER_NONE)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_TOWER_SIDE)
            _side = data;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_MOVE_TO_ATTACK, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_DEMOLISHER_ATTACK)
            return;

        me->SetFacingTo(me->GetAbsoluteAngle(DemolisherTargetPos[TowerIndex(_side)]));
        _events.ScheduleEvent(EVENT_BOMBARD, 1s);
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
                case EVENT_MOVE_TO_ATTACK:
                    if (_side != TOWER_NONE)
                        me->GetMotionMaster()->MovePoint(POINT_DEMOLISHER_ATTACK, DemolisherAttackPos[TowerIndex(_side)]);
                    break;
                case EVENT_BOMBARD:
                    // Bombard 148302 picks its impact point through a nearby-entry search that cannot tell the two towers
                    // apart, so the impact (148311) is cast on the tower this demolisher was sent to.
                    me->CastSpell(DemolisherTargetPos[TowerIndex(_side)], SPELL_BOMBARD_DMG, true);
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    uint32 _side;
    EventMap _events;
};

// 147068 - Flames of Galakrond: the tick of the mark launches the fireball from Galakras towards the marked player
class spell_galakras_flames_of_galakrond : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !caster->IsCreature() || !caster->IsAIEnabled())
            return;

        if (HasAreaTriggerData(AT_FLAMES_OF_GALAKROND))
        {
            caster->GetAI()->SetGUID(target->GetGUID(), DATA_FLAMES_OF_GALAKROND_TARGET);
            caster->CastSpell(caster->GetPosition(), SPELL_FLAMES_OF_GALAKROND_AREATRIGGER, true);
        }
        else
        {
            // Without the area trigger data the fireball cannot travel: it explodes on the marked player at full damage
            caster->CastSpell(target->GetPosition(), SPELL_FLAMES_OF_GALAKROND_DMG, true);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_galakras_flames_of_galakrond::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 147514 - Anti-Air Cannon: the second stack brings Galakras down
class spell_galakras_anti_air_cannon : public SpellScript
{
    void HandleAfterHit()
    {
        Unit* target = GetHitUnit();
        Aura* aura = GetHitAura();
        if (!target || !aura || aura->GetStackAmount() < ANTI_AIR_CANNON_HITS)
            return;

        if (Creature* galakras = target->ToCreature())
            if (galakras->GetEntry() == NPC_GALAKRAS && galakras->IsAIEnabled())
                galakras->AI()->DoAction(ACTION_GALAKRAS_DOWN);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_galakras_anti_air_cannon::HandleAfterHit);
    }
};

// 148120 - Tower Strength: the alternate power bar drops by 10 per dead defender of the tower
class spell_galakras_tower_strength : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetUnitOwner();
        Creature* tower = ObjectAccessor::GetCreature(*owner, GetCasterGUID());
        if (!tower || !tower->IsAIEnabled())
        {
            Remove();
            return;
        }

        uint32 defendersLeft = tower->AI()->GetData(DATA_DEFENDERS_LEFT);
        if (!defendersLeft)
        {
            Remove();
            return;
        }

        int32 power = 100 - int32(TOWER_DEFENDERS_COUNT - defendersLeft) * 10;
        if (owner->GetPower(POWER_ALTERNATE_POWER) != power)
            owner->SetPower(POWER_ALTERNATE_POWER, power);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_galakras_tower_strength::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 146769 - Crusher's Call: the players hit leap to Thranok
class spell_galakras_crushers_call : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CRUSHERS_CALL_JUMP });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        target->CastSpell(caster->GetPosition(), SPELL_CRUSHERS_CALL_JUMP, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_galakras_crushers_call::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 148522 - Tidal Wave: hits one random enemy
class spell_galakras_tidal_wave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TIDAL_WAVE_DUMMY, SPELL_TIDAL_WAVE_DMG });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_TIDAL_WAVE_DUMMY, true);
        caster->CastSpell(target, SPELL_TIDAL_WAVE_DMG, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_galakras_tidal_wave::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_galakras_tidal_wave::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 147204 - Shattering Roar: spares the players standing in a tower; effect 1 (an any-entry area) only hits players
class spell_galakras_shattering_roar : public SpellScript
{
    void FilterEnemies(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->HasAura(SPELL_IN_A_TOWER);
        });
    }

    void FilterPlayers(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            return !target->IsPlayer();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_galakras_shattering_roar::FilterEnemies, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_galakras_shattering_roar::FilterPlayers, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 146764 - Flame Arrows (area trigger 1259): burning ground
struct at_galakras_flame_arrows : AreaTriggerAI
{
    at_galakras_flame_arrows(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit->IsPlayer() || !caster->IsValidAttackTarget(unit))
            return;

        caster->AddAura(SPELL_FLAME_ARROWS_PERIODIC, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_FLAME_ARROWS_PERIODIC, at->GetCasterGuid());
    }
};

// 146991 - Flames of Galakrond (area trigger 1265): the fireball travels to the marked player, burns everyone it passes
// through and explodes at the end, weaker for every player it hit on the way
struct at_galakras_flames_of_galakrond : AreaTriggerAI
{
    at_galakras_flames_of_galakrond(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _hitCount(0), _exploded(false) { }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsCreature() || !caster->IsAIEnabled())
            return;

        Unit* target = ObjectAccessor::GetUnit(*at, caster->ToCreature()->AI()->GetGUID(DATA_FLAMES_OF_GALAKROND_TARGET));
        if (!target)
            return;

        std::vector<G3D::Vector3> path;
        path.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        path.emplace_back(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        at->InitSplines(path);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit->IsPlayer() || !caster->IsValidAttackTarget(unit))
            return;

        caster->CastSpell(unit, SPELL_FLAMES_OF_GALAKROND_PERIODIC, true);
        ++_hitCount;
    }

    void OnDestinationReached() override
    {
        Explode();
        at->Remove();
    }

    void OnRemove() override
    {
        Explode();
    }

private:
    void Explode()
    {
        if (_exploded)
            return;

        _exploded = true;

        // Also reached when Galakras dies or resets and his area triggers are removed: no explosion then
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsAlive() || !caster->IsInCombat())
            return;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_FLAMES_OF_GALAKROND_DMG, caster->GetMap()->GetDifficultyID());
        if (!spellInfo)
            return;

        float const baseDamage = float(spellInfo->GetEffect(EFFECT_0).CalcValue(caster));
        float const reduction = float(FLAMES_REFERENCE_REDUCTION) * (caster->GetMap()->IsHeroicOrHigher() ? 2.0f : 1.0f) / float(FLAMES_REFERENCE_BASE_DAMAGE);
        float const minDamage = baseDamage * float(FLAMES_REFERENCE_MIN_DAMAGE) / float(FLAMES_REFERENCE_BASE_DAMAGE);

        float damage = baseDamage * (1.0f - reduction * float(_hitCount));
        if (damage < minDamage)
            damage = frand(minDamage / 2.0f, minDamage);

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(int32(damage));
        caster->CastSpell(at->GetPosition(), SPELL_FLAMES_OF_GALAKROND_DMG, args);
    }

    uint32 _hitCount;
    bool _exploded;
};

void AddSC_boss_galakras()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_galakras);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_warlord_zaela);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_korkron_elite_sniper);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_master_cannoneer_dagryn);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_lieutenant_krugruk);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_flameslinger);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_grunt_tower);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_high_enforcer_thranok);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_korgra_the_snake);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_bonecrusher);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_ebon_stalker);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_flagbearer);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_war_banner);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_grunt);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_proto_drake);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_dragonmaw_tidal_shaman);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_healing_tide_totem);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_anti_air_turret);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_tower);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_galakras_korkron_demolisher);

    RegisterSpellScript(spell_galakras_flames_of_galakrond);
    RegisterSpellScript(spell_galakras_anti_air_cannon);
    RegisterSpellScript(spell_galakras_tower_strength);
    RegisterSpellScript(spell_galakras_crushers_call);
    RegisterSpellScript(spell_galakras_tidal_wave);
    RegisterSpellScript(spell_galakras_shattering_roar);

    RegisterAreaTriggerAI(at_galakras_flame_arrows);
    RegisterAreaTriggerAI(at_galakras_flames_of_galakrond);
}
