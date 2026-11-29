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
#include "Containers.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <set>

enum ShaOfPrideTextsNorushen
{
    SAY_NORUSHEN_GIFT_OF_THE_TITANS = 0,
    SAY_NORUSHEN_FINAL_GIFT         = 1,
    SAY_NORUSHEN_INTRO_1            = 2,
    SAY_NORUSHEN_INTRO_2            = 3
};

enum ShaOfPrideTexts
{
    SAY_AGGRO                       = 0,
    SAY_DEATH                       = 1,
    SAY_UNLEASHED                   = 2,
    SAY_INTRO                       = 3,
    SAY_KILL                        = 4,
    SAY_SELF_REFLECTION             = 5,
    SAY_SWELLING_PRIDE              = 6,
    SAY_CORRUPTED_PRISON            = 7
};

enum ShaOfPrideTextsJaina
{
    SAY_JAINA_OUTRO_1               = 0,
    SAY_JAINA_OUTRO_2               = 1,
    SAY_JAINA_OUTRO_3               = 2,
    SAY_JAINA_OUTRO_4               = 3,
    SAY_JAINA_OUTRO_5               = 4
};

enum ShaOfPrideTextsLorthemar
{
    SAY_LORTHEMAR_OUTRO_1           = 0,
    SAY_LORTHEMAR_OUTRO_2           = 1,
    SAY_LORTHEMAR_OUTRO_3           = 2,
    SAY_LORTHEMAR_OUTRO_4           = 3,
    SAY_LORTHEMAR_OUTRO_5           = 4
};

enum ShaOfPrideMisc
{
    SOUND_SHA_OF_PRIDE_DEATH        = 38897,

    SHA_ENERGY_MAX                  = 100,
    SHA_ENERGY_TICK                 = 600,  // one energy point every 0.6s, Swelling Pride every minute
    PRIDE_MAX                       = 100,
    PRIDE_DEFAULT_INCREASE          = 5,

    MAX_LINGERING_CORRUPTIONS       = 10,

    // Target counts. Map::Is25ManRaid() is never true on the 7.3.5 raid difficulties, so the 10-player values apply.
    MARK_OF_ARROGANCE_COUNT_10      = 2,
    MARK_OF_ARROGANCE_COUNT_25      = 5,
    GIFT_OF_THE_TITANS_COUNT_10     = 2,
    GIFT_OF_THE_TITANS_COUNT_25     = 5,
    POWER_OF_THE_TITANS_NEEDED_10   = 2,
    POWER_OF_THE_TITANS_NEEDED_25   = 7,
    SELF_REFLECTION_COUNT           = 5
};

enum ShaOfPrideSpells
{
    // Intro
    SPELL_SHA_VORTEX                = 146024,

    // Lingering Corruption
    SPELL_CORRUPTED_TOUCH           = 149207,
    SPELL_CORRUPTED_TOUCH_DMG       = 149209,

    // Sha of Pride
    SPELL_ZERO_POWER                = 72242,
    SPELL_BERSERK                   = 26662,
    SPELL_PRIDE                     = 144343,
    SPELL_SWELLING_PRIDE            = 144400,
    SPELL_BURSTING_PRIDE            = 144910, // 25-49 pride
    SPELL_PROJECTION_VISUAL         = 144952, // 50-74 pride
    SPELL_PROJECTION_EXPLODE        = 145526, // explosion visual without damage
    SPELL_PROJECTION_MISSILE        = 145066, // triggers 145324, which is not in the 7.3.5 data
    SPELL_PROJECTION_DMG            = 145320,
    SPELL_PROJECTION_MARK           = 146822,
    SPELL_AURA_OF_PRIDE             = 146817, // 75-99 pride
    SPELL_OVERCOME                  = 144843, // 100 pride, buff
    SPELL_OVERCOME_CHARM            = 144863, // 100 pride and Swelling Pride, mind control
    SPELL_MARK_OF_ARROGANCE         = 144351,
    SPELL_WOUNDED_PRIDE             = 144358,
    SPELL_SELF_REFLECTION           = 144800,
    SPELL_SELF_REFLECTION_SPAWN     = 144784,
    SPELL_SELF_REFLECTION_DMG       = 144788,
    SPELL_REACHING_ATTACK           = 144774,
    SPELL_UNLEASHED                 = 144832,
    SPELL_CORRUPTED_PRISON_WEST     = 144574,
    SPELL_CORRUPTED_PRISON_NORTH    = 144636,
    SPELL_CORRUPTED_PRISON_EAST     = 144683,
    SPELL_CORRUPTED_PRISON_SOUTH    = 144684,
    SPELL_CORRUPTED_PRISON_KNOCK    = 144615, // knocks players away from the prison

    // Norushen
    SPELL_GIFT_OF_THE_TITANS        = 146595,
    SPELL_GIFT_OF_THE_TITANS_1      = 144359,
    SPELL_GIFT_OF_THE_TITANS_2      = 146594,
    SPELL_POWER_OF_THE_TITANS       = 144364,
    SPELL_FINAL_GIFT                = 144854,

    // Manifestation of Pride
    SPELL_MANIFESTATION_SPAWN       = 144778,
    SPELL_MOCKING_BLAST             = 144379,
    SPELL_LAST_WORD                 = 144370,

    // Heroic: Rift of Corruption
    SPELL_UNSTABLE_CORRUPTION       = 147183, // on the boss, periodically summons a Rift of Corruption
    SPELL_RIFT_OF_CORRUPTION_VISUAL = 147186,
    SPELL_RIFT_OF_CORRUPTION_CLOSE  = 147199,
    SPELL_UNSTABLE_CORRUPTION_RIFT  = 147389, // on the rift, periodic
    SPELL_UNSTABLE_CORRUPTION_MISSILE = 147391,
    SPELL_COLLAPSING_RIFT           = 147388,
    SPELL_WEAKENED_RESOLVE          = 147207
};

enum ShaOfPrideCreatures
{
    NPC_MANIFESTATION_OF_PRIDE      = 71946,
    NPC_REFLECTION                  = 72172,
    NPC_SHADOW_PRISON               = 72017,
    NPC_SHA_VORTEX                  = 72239,
    NPC_RIFT_OF_CORRUPTION          = 72846
};

enum ShaOfPrideEvents
{
    // Norushen
    EVENT_SPAWN_SHA_OF_PRIDE        = 1,
    EVENT_GIFT_OF_THE_TITANS,
    EVENT_FINAL_GIFT,

    // Sha of Pride
    EVENT_BERSERK,
    EVENT_REACHING_ATTACK,
    EVENT_MARK_OF_ARROGANCE,
    EVENT_SHADOW_PRISON,
    EVENT_SWELLING_PRIDE,
    EVENT_WOUNDED_PRIDE,
    EVENT_MANIFESTATION,
    EVENT_SELF_REFLECTION,

    // Adds
    EVENT_REFLECTION_DMG,
    EVENT_GET_READY,
    EVENT_MOVE,
    EVENT_MOCKING_BLAST,

    // Outro
    EVENT_OUTRO_1,
    EVENT_OUTRO_2,
    EVENT_OUTRO_3,
    EVENT_OUTRO_4,
    EVENT_OUTRO_PORTAL,
    EVENT_OUTRO_5
};

enum ShaOfPrideActions
{
    ACTION_LINGERING_CORRUPTION_DIED = 1,
    ACTION_UNLEASHED,
    ACTION_NORUSHEN_RESET,
    ACTION_COMBAT_START
};

enum ShaOfPrideData
{
    DATA_TRAPPED_PLAYER             = 1,
    DATA_TRAP_DEACTIVATED
};

namespace
{
Position const ShaVortexPos = { 747.83f, 1112.96f, 356.08f, 4.96f };
Position const ManifestationPos = { 735.34f, 1173.69f, 356.08f, 4.88f };

Position const JainaPortalPos = { 785.54f, 1171.07f, 356.08f, 4.14f };
Position const JainaNearPortalPos = { 782.49f, 1165.84f, 356.08f, 0.82f };
Position const LorthemarPortalPos = { 688.79f, 1151.24f, 356.08f, 5.81f };
Position const LorthemarNearPortalPos = { 695.27f, 1146.95f, 356.08f, 2.62f };

Position const GalakrasAlliancePos = { 1366.50f, -5416.54f, 10.47f, 1.59f };
Position const GalakrasHordePos = { 1767.58f, -5265.74f, 6.97f, 2.90f };

Position const PrisonPos[MAX_SHADOW_PRISONS] =
{
    { 764.30f, 1137.92f, 356.08f, 4.17f }, // west
    { 772.71f, 1096.25f, 356.08f, 2.53f }, // north
    { 731.98f, 1087.30f, 356.08f, 0.93f }, // east
    { 722.91f, 1128.89f, 356.08f, 5.65f }  // south
};

Position const RiftOfCorruptionPos[] =
{
    { 756.455688f, 1070.445679f, 356.08f, 0.214239f },
    { 788.021362f, 1083.490234f, 356.08f, 0.635736f },
    { 790.660400f, 1116.040039f, 356.08f, 1.716968f },
    { 778.604553f, 1155.088501f, 356.08f, 2.217879f },
    { 743.775757f, 1155.686401f, 356.08f, 3.354089f },
    { 706.478577f, 1142.788574f, 356.08f, 4.007716f },
    { 705.524841f, 1106.764282f, 356.08f, 4.829329f },
    { 719.434448f, 1072.366943f, 356.08f, 5.452409f }
};

uint32 const PrisonSpells[MAX_SHADOW_PRISONS] =
{
    SPELL_CORRUPTED_PRISON_WEST,
    SPELL_CORRUPTED_PRISON_NORTH,
    SPELL_CORRUPTED_PRISON_EAST,
    SPELL_CORRUPTED_PRISON_SOUTH
};

uint32 const PrisonDataIds[MAX_SHADOW_PRISONS] =
{
    DATA_WEST_SHADOW_PRISON,
    DATA_NORTH_SHADOW_PRISON,
    DATA_EAST_SHADOW_PRISON,
    DATA_SOUTH_SHADOW_PRISON
};

uint32 const PrisonTrapDataIds[MAX_SHADOW_PRISONS][MAX_SHADOW_PRISON_TRAPS] =
{
    { DATA_WEST_SHADOW_PRISON_A,  DATA_WEST_SHADOW_PRISON_B,  DATA_WEST_SHADOW_PRISON_C  },
    { DATA_NORTH_SHADOW_PRISON_A, DATA_NORTH_SHADOW_PRISON_B, DATA_NORTH_SHADOW_PRISON_C },
    { DATA_EAST_SHADOW_PRISON_A,  DATA_EAST_SHADOW_PRISON_B,  DATA_EAST_SHADOW_PRISON_C  },
    { DATA_SOUTH_SHADOW_PRISON_A, DATA_SOUTH_SHADOW_PRISON_B, DATA_SOUTH_SHADOW_PRISON_C }
};

uint32 GetPrisonSpellForTrapEntry(uint32 entry)
{
    switch (entry)
    {
        case GO_WEST_SHADOW_PRISON_A:
        case GO_WEST_SHADOW_PRISON_B:
        case GO_WEST_SHADOW_PRISON_C:
            return SPELL_CORRUPTED_PRISON_WEST;
        case GO_NORTH_SHADOW_PRISON_A:
        case GO_NORTH_SHADOW_PRISON_B:
        case GO_NORTH_SHADOW_PRISON_C:
            return SPELL_CORRUPTED_PRISON_NORTH;
        case GO_EAST_SHADOW_PRISON_A:
        case GO_EAST_SHADOW_PRISON_B:
        case GO_EAST_SHADOW_PRISON_C:
            return SPELL_CORRUPTED_PRISON_EAST;
        case GO_SOUTH_SHADOW_PRISON_A:
        case GO_SOUTH_SHADOW_PRISON_B:
        case GO_SOUTH_SHADOW_PRISON_C:
            return SPELL_CORRUPTED_PRISON_SOUTH;
        default:
            return 0;
    }
}

void TryIncreasePrideOnUnit(Unit* target, int32 prideToAdd)
{
    int32 currentPride = target->GetPower(POWER_ALTERNATE_POWER);
    if (currentPride >= PRIDE_MAX)
        return;

    if (target->HasAura(SPELL_GIFT_OF_THE_TITANS_1) || target->HasAura(SPELL_GIFT_OF_THE_TITANS_2))
        return;

    target->SetPower(POWER_ALTERNATE_POWER, std::min<int32>(currentPride + prideToAdd, PRIDE_MAX));
}

Creature* GetShaOfPride(WorldObject* searcher)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        return instance->instance->GetCreature(instance->GetGuidData(DATA_SHA_OF_PRIDE));

    return nullptr;
}

Creature* GetPrideNorushen(WorldObject* searcher)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        return instance->instance->GetCreature(instance->GetGuidData(DATA_SHA_OF_PRIDE_NORUSHEN));

    return nullptr;
}

bool IsTankOrHealer(Player const* player)
{
    ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
    return spec && (spec->GetRole() == ChrSpecializationRole::Tank || spec->GetRole() == ChrSpecializationRole::Healer);
}

// Corrupted Prison bookkeeping: four prisons, each with three floor traps of which two are armed per catch.
class PrisonController
{
    struct PrisonData
    {
        ObjectGuid TargetGuid;
        uint32 SpellId = 0;

        bool HasPlayer() const { return !TargetGuid.IsEmpty(); }
        void Clear() { TargetGuid.Clear(); SpellId = 0; }
    };

    public:
        explicit PrisonController(Creature* owner) : _owner(owner) { }

        bool HasFreePrison() const
        {
            for (PrisonData const& prison : _prisons)
                if (!prison.HasPlayer())
                    return true;

            return false;
        }

        bool CatchPlayer(Player* player)
        {
            if (GetPrisonIndexByPlayer(player->GetGUID()) >= 0)
                return false;

            int8 prison = GetFreePrisonIndex();
            if (prison < 0)
                return false;

            uint32 spellId = PrisonSpells[prison];

            if (Creature* prisonTrigger = _owner->SummonCreature(NPC_SHADOW_PRISON, PrisonPos[prison], TEMPSUMMON_TIMED_DESPAWN, 1s))
                prisonTrigger->CastSpell(prisonTrigger, SPELL_CORRUPTED_PRISON_KNOCK, true);

            player->InterruptNonMeleeSpells(false);
            _owner->CastSpell(player, spellId, true);

            ActivatePrisonAndTraps(uint8(prison), player->GetGUID(), spellId);
            return true;
        }

        void FreePlayer(ObjectGuid const& playerGuid)
        {
            int8 prison = GetPrisonIndexByPlayer(playerGuid);
            if (prison >= 0)
                DeactivatePrisonAndTraps(uint8(prison));
        }

        void DeactivateAllPrisons()
        {
            for (uint8 i = 0; i < MAX_SHADOW_PRISONS; ++i)
                DeactivatePrisonAndTraps(i);
        }

    private:
        GameObject* GetGameObject(uint32 dataId) const
        {
            InstanceScript* instance = _owner->GetInstanceScript();
            if (!instance)
                return nullptr;

            return instance->instance->GetGameObject(instance->GetGuidData(dataId));
        }

        int8 GetFreePrisonIndex() const
        {
            for (uint8 i = 0; i < MAX_SHADOW_PRISONS; ++i)
                if (!_prisons[i].HasPlayer())
                    return int8(i);

            return -1;
        }

        int8 GetPrisonIndexByPlayer(ObjectGuid const& playerGuid) const
        {
            if (playerGuid.IsEmpty())
                return -1;

            for (uint8 i = 0; i < MAX_SHADOW_PRISONS; ++i)
                if (_prisons[i].TargetGuid == playerGuid)
                    return int8(i);

            return -1;
        }

        void ActivatePrisonAndTraps(uint8 prison, ObjectGuid const& playerGuid, uint32 spellId)
        {
            if (GameObject* prisonGo = GetGameObject(PrisonDataIds[prison]))
                prisonGo->SetGoState(GO_STATE_ACTIVE);

            uint8 skipTrap = urand(0, MAX_SHADOW_PRISON_TRAPS - 1);
            for (uint8 j = 0; j < MAX_SHADOW_PRISON_TRAPS; ++j)
            {
                if (j == skipTrap)
                    continue;

                if (GameObject* trap = GetGameObject(PrisonTrapDataIds[prison][j]))
                {
                    trap->SetGoState(GO_STATE_READY);
                    if (trap->AI())
                        trap->AI()->SetGUID(playerGuid, DATA_TRAPPED_PLAYER);
                }
            }

            _prisons[prison].TargetGuid = playerGuid;
            _prisons[prison].SpellId = spellId;
        }

        void DeactivatePrisonAndTraps(uint8 prison)
        {
            if (_prisons[prison].HasPlayer())
                if (Player* player = ObjectAccessor::GetPlayer(*_owner, _prisons[prison].TargetGuid))
                    player->RemoveAurasDueToSpell(_prisons[prison].SpellId);

            _prisons[prison].Clear();

            if (GameObject* prisonGo = GetGameObject(PrisonDataIds[prison]))
                prisonGo->SetGoState(GO_STATE_READY);

            for (uint8 j = 0; j < MAX_SHADOW_PRISON_TRAPS; ++j)
                if (GameObject* trap = GetGameObject(PrisonTrapDataIds[prison][j]))
                    trap->SetGoState(GO_STATE_ACTIVE);
        }

        Creature* _owner;
        PrisonData _prisons[MAX_SHADOW_PRISONS];
};
}

// 71734 - Sha of Pride
struct boss_sha_of_pride : public BossAI
{
    boss_sha_of_pride(Creature* creature) : BossAI(creature, DATA_SHA_OF_PRIDE), _prisons(creature), _combatAuras(creature),
        _energyTimer(SHA_ENERGY_TICK), _unleashed(false)
    {
        me->setActive(true);
        SetCombatMovement(false);
        _combatAuras.RegisterCombatAura(SPELL_PRIDE);
    }

    void Reset() override
    {
        _Reset();

        me->SetBoundingRadius(21.0f);
        me->SetCombatReach(21.0f);
        me->SetReactState(REACT_DEFENSIVE);

        _prisons.DeactivateAllPrisons();

        InitPowers();
        KillOvercomePlayers();
        RemoveEncounterAuras();

        if (Creature* norushen = GetPrideNorushen(me))
            if (norushen->IsAIEnabled())
                norushen->AI()->DoAction(ACTION_NORUSHEN_RESET);

        _energyTimer = SHA_ENERGY_TICK;
        _unleashed = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        if (instance->GetBossState(DATA_SHA_OF_PRIDE) != IN_PROGRESS) // evaded: required bosses not done
            return;

        Talk(SAY_AGGRO);

        events.ScheduleEvent(EVENT_REACHING_ATTACK, 2s);
        events.ScheduleEvent(EVENT_MARK_OF_ARROGANCE, 20500ms);
        events.ScheduleEvent(EVENT_SELF_REFLECTION, 20500ms);
        events.ScheduleEvent(EVENT_SHADOW_PRISON, 42s);
        events.ScheduleEvent(EVENT_WOUNDED_PRIDE, 10s);
        events.ScheduleEvent(EVENT_MANIFESTATION, 48s);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        // The 5.4 heroic mechanics live on as heroic and mythic on 7.3.5
        if (me->GetMap()->IsHeroicOrHigher())
            DoCastSelf(SPELL_UNSTABLE_CORRUPTION, true);

        ApplyPrideOnPlayers();

        if (Creature* norushen = GetPrideNorushen(me))
            if (norushen->IsAIEnabled())
                norushen->AI()->DoAction(ACTION_COMBAT_START);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // Only the hostile adds join the fight; rifts and the prison trigger are friendly helpers.
        if (me->IsEngaged() && (summon->GetEntry() == NPC_MANIFESTATION_OF_PRIDE || summon->GetEntry() == NPC_REFLECTION))
            DoZoneInCombat(summon);
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type == DATA_TRAP_DEACTIVATED)
            _prisons.FreePlayer(guid);
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        Talk(SAY_KILL);
        _prisons.FreePlayer(victim->GetGUID());
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        DoPlaySoundToSet(me, SOUND_SHA_OF_PRIDE_DEATH);

        KillOvercomePlayers();
        RemoveEncounterAuras();
        _prisons.DeactivateAllPrisons();

        ObjectGuid chestGuid = instance->GetGuidData(DATA_VAULT_OF_FORBIDDEN_TREASURES);
        if (!chestGuid.IsEmpty())
            instance->DoRespawnGameObject(chestGuid, 24h);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);
        UpdateEnergy(diff);
        _combatAuras.UpdateCombatAuras(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (CheckUnleashed())
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_REACHING_ATTACK:
                    if (me->GetVictim() && !me->IsWithinMeleeRange(me->GetVictim()))
                        DoCastVictim(SPELL_REACHING_ATTACK);
                    events.Repeat(2s);
                    break;
                case EVENT_MARK_OF_ARROGANCE:
                    DoCastAOE(SPELL_MARK_OF_ARROGANCE);
                    events.Repeat(20500ms);
                    break;
                case EVENT_SWELLING_PRIDE:
                    Talk(SAY_SWELLING_PRIDE);
                    DoCastAOE(SPELL_SWELLING_PRIDE);
                    events.RescheduleEvent(EVENT_WOUNDED_PRIDE, 11s);
                    events.RescheduleEvent(EVENT_MANIFESTATION, 48s);
                    events.RescheduleEvent(EVENT_SELF_REFLECTION, 20500ms);
                    events.RescheduleEvent(EVENT_SHADOW_PRISON, 42s);
                    break;
                case EVENT_SHADOW_PRISON:
                    Talk(SAY_CORRUPTED_PRISON);
                    DoShadowPrison();
                    events.Repeat(42s);
                    break;
                case EVENT_WOUNDED_PRIDE:
                    DoCastVictim(SPELL_WOUNDED_PRIDE);
                    events.Repeat(26s);
                    break;
                case EVENT_MANIFESTATION:
                    // The reference spawns two on 25-player difficulties; none of those exist on 7.3.5.
                    me->SummonCreature(NPC_MANIFESTATION_OF_PRIDE, ManifestationPos);
                    break;
                case EVENT_SELF_REFLECTION:
                    Talk(SAY_SELF_REFLECTION);
                    DoCastSelf(SPELL_SELF_REFLECTION);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void InitPowers()
    {
        me->AddAura(SPELL_ZERO_POWER, me);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, SHA_ENERGY_MAX);
        me->SetPower(POWER_ENERGY, 0);
    }

    // Swelling Pride costs the full 100 energy (SpellPower), so the cycle restarts on its own.
    void UpdateEnergy(uint32 diff)
    {
        if (_energyTimer > diff)
        {
            _energyTimer -= diff;
            return;
        }

        _energyTimer = SHA_ENERGY_TICK;

        int32 energy = me->GetPower(POWER_ENERGY);
        if (energy >= SHA_ENERGY_MAX)
            return;

        if (energy + 1 >= SHA_ENERGY_MAX)
            events.ScheduleEvent(EVENT_SWELLING_PRIDE, 1ms);

        me->SetPower(POWER_ENERGY, energy + 1);
    }

    void ApplyPrideOnPlayers()
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster())
                    me->AddAura(SPELL_PRIDE, player);
    }

    void RemoveEncounterAuras()
    {
        for (uint32 spellId : PrisonSpells)
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PRIDE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_OVERCOME);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_OVERCOME_CHARM);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ARROGANCE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GIFT_OF_THE_TITANS_1);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GIFT_OF_THE_TITANS_2);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_POWER_OF_THE_TITANS);
    }

    // Players mind controlled by Overcome are killed when the encounter ends.
    void KillOvercomePlayers()
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && player->HasAura(SPELL_OVERCOME_CHARM))
                    Unit::Kill(me, player);
    }

    void DoShadowPrison()
    {
        // RAID_MODE(2, 4, 2, 4) in the reference: always 4 on the 7.3.5 raid difficulties.
        std::list<Unit*> targets;
        SelectTargetList(targets, MAX_SHADOW_PRISONS, SelectTargetMethod::Random, 0, [](Unit* target)
        {
            Player* player = target->ToPlayer();
            return player && !IsTankOrHealer(player);
        });

        Unit* victim = me->GetVictim();
        if (targets.size() > 1)
            targets.remove(victim);
        else if (targets.empty() && victim)
            targets.push_back(victim);

        for (Unit* target : targets)
            if (Player* player = target->ToPlayer())
                if (!_prisons.CatchPlayer(player))
                    break;
    }

    bool CheckUnleashed()
    {
        if (_unleashed || me->GetHealthPct() > 30.0f)
            return false;

        _unleashed = true;
        Talk(SAY_UNLEASHED);
        DoCastSelf(SPELL_UNLEASHED);
        return true;
    }

    PrisonController _prisons;
    SiegeOfOrgrimmar::CombatAuraHelper _combatAuras;
    uint32 _energyTimer;
    bool _unleashed;
};

// 71965 - Norushen (Sha of Pride room)
struct npc_sha_of_pride_norushen : public ScriptedAI
{
    npc_sha_of_pride_norushen(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _introDone(false), _shaSpawned(false), _finalGiftDone(false), _lingeringCorruptionCount(0)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _introDone = false;
        _shaSpawned = false;
        _finalGiftDone = false;
        _lingeringCorruptionCount = 0;
        // _shaVortexGuid is kept on purpose
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        SpawnVortexAndLingeringCorruption();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_introDone || !who->IsPlayer() || !me->IsWithinDistInMap(who, 10.0f))
            return;

        _introDone = true;
        Talk(SAY_NORUSHEN_INTRO_1);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_LINGERING_CORRUPTION_DIED:
                UpdateLingeringCorruption();
                break;
            case ACTION_UNLEASHED:
                _events.CancelEvent(EVENT_GIFT_OF_THE_TITANS);
                _events.ScheduleEvent(EVENT_FINAL_GIFT, 100ms);
                break;
            case ACTION_NORUSHEN_RESET:
                _finalGiftDone = false;
                _events.CancelEvent(EVENT_GIFT_OF_THE_TITANS);
                _events.CancelEvent(EVENT_FINAL_GIFT);
                if (!me->IsAlive())
                    me->Respawn();
                break;
            case ACTION_COMBAT_START:
                _events.ScheduleEvent(EVENT_GIFT_OF_THE_TITANS, 20s);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_SPAWN_SHA_OF_PRIDE:
                    if (CanSpawnShaOfPride())
                        if (Creature* sha = me->SummonCreature(NPC_SHA_OF_PRIDE, ShaVortexPos))
                            if (sha->IsAIEnabled())
                                sha->AI()->Talk(SAY_INTRO);
                    break;
                case EVENT_GIFT_OF_THE_TITANS:
                    Talk(SAY_NORUSHEN_GIFT_OF_THE_TITANS);
                    DoCastSelf(SPELL_GIFT_OF_THE_TITANS);
                    _events.Repeat(40s);
                    break;
                case EVENT_FINAL_GIFT:
                    FinalGift();
                    return;
                default:
                    break;
            }
        }
    }

private:
    void SpawnVortexAndLingeringCorruption()
    {
        if (!_instance || _instance->GetBossState(DATA_SHA_OF_PRIDE) == DONE)
            return;

        // Do not repopulate the room when Norushen respawns after a wipe: the Sha is already there.
        if (!_instance->GetGuidData(DATA_SHA_OF_PRIDE).IsEmpty())
            return;

        if (me->GetMap()->GetCreature(_shaVortexGuid))
            return;

        if (Creature* vortex = me->SummonCreature(NPC_SHA_VORTEX, ShaVortexPos))
        {
            _shaVortexGuid = vortex->GetGUID();
            vortex->AddAura(SPELL_SHA_VORTEX, vortex);

            for (uint8 i = 0; i < MAX_LINGERING_CORRUPTIONS; ++i)
                vortex->SummonCreature(NPC_LINGERING_CORRUPTION, vortex->GetRandomNearPosition(frand(20.0f, 60.0f)));
        }
    }

    void UpdateLingeringCorruption()
    {
        if (_shaSpawned)
            return;

        ++_lingeringCorruptionCount;

        if (!_introDone)
        {
            _introDone = true;
            Talk(SAY_NORUSHEN_INTRO_1);
        }

        if (_lingeringCorruptionCount < MAX_LINGERING_CORRUPTIONS)
            return;

        _shaSpawned = true;
        Talk(SAY_NORUSHEN_INTRO_2);

        if (Creature* vortex = me->GetMap()->GetCreature(_shaVortexGuid))
            vortex->DespawnOrUnsummon();

        if (CanSpawnShaOfPride())
            _events.ScheduleEvent(EVENT_SPAWN_SHA_OF_PRIDE, 10s);
    }

    bool CanSpawnShaOfPride() const
    {
        if (!_instance)
            return false;

        if (!_instance->GetGuidData(DATA_SHA_OF_PRIDE).IsEmpty())
            return false;

        EncounterState state = _instance->GetBossState(DATA_SHA_OF_PRIDE);
        return state != IN_PROGRESS && state != DONE;
    }

    void FinalGift()
    {
        if (_finalGiftDone)
            return;

        _finalGiftDone = true;
        _events.CancelEvent(EVENT_GIFT_OF_THE_TITANS);

        Talk(SAY_NORUSHEN_FINAL_GIFT);
        DoCastAOE(SPELL_FINAL_GIFT, true);
        if (_instance)
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_OVERCOME);

        Unit::Kill(me, me);
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _shaVortexGuid;
    bool _introDone;
    bool _shaSpawned;
    bool _finalGiftDone;
    uint32 _lingeringCorruptionCount;
};

// 72791 - Lingering Corruption
struct npc_sha_of_pride_lingering_corruption : public ScriptedAI
{
    npc_sha_of_pride_lingering_corruption(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_CORRUPTED_TOUCH, true);

        if (Creature* norushen = GetPrideNorushen(me))
            if (norushen->IsAIEnabled())
                norushen->AI()->DoAction(ACTION_LINGERING_CORRUPTION_DIED);

        me->DespawnOrUnsummon(2s);
    }
};

// 71946 - Manifestation of Pride
struct npc_sha_of_pride_manifestation_of_pride : public ScriptedAI
{
    npc_sha_of_pride_manifestation_of_pride(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_MANIFESTATION_SPAWN, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_GET_READY, 3s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_LAST_WORD, true);
        me->DespawnOrUnsummon(2s);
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
                case EVENT_GET_READY:
                    me->RemoveAurasDueToSpell(SPELL_MANIFESTATION_SPAWN);
                    _events.ScheduleEvent(EVENT_MOVE, 2s);
                    break;
                case EVENT_MOVE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    _events.ScheduleEvent(EVENT_MOCKING_BLAST, 1ms);
                    break;
                case EVENT_MOCKING_BLAST:
                    DoCastAOE(SPELL_MOCKING_BLAST);
                    _events.Repeat(3s);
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

// 72172 - Reflection
struct npc_sha_of_pride_reflection : public ScriptedAI
{
    npc_sha_of_pride_reflection(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_SELF_REFLECTION_SPAWN, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_REFLECTION_DMG, 3s);
        _events.ScheduleEvent(EVENT_MOVE, 4s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(2s);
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
                case EVENT_MOVE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_REFLECTION_DMG:
                    DoCastAOE(SPELL_SELF_REFLECTION_DMG);
                    me->RemoveAurasDueToSpell(SPELL_SELF_REFLECTION_SPAWN);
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

// 72846 - Rift of Corruption (heroic)
struct npc_sha_of_pride_rift_of_corruption : public ScriptedAI
{
    npc_sha_of_pride_rift_of_corruption(Creature* creature) : ScriptedAI(creature), _checkCloseTimer(1000), _closing(false)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->AddAura(SPELL_RIFT_OF_CORRUPTION_VISUAL, me);
        DoCastSelf(SPELL_UNSTABLE_CORRUPTION_RIFT, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_closing)
            return;

        if (_checkCloseTimer > diff)
        {
            _checkCloseTimer -= diff;
            return;
        }

        _checkCloseTimer = 1000;

        // A player without Weakened Resolve stepping into the rift closes it.
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 2.0f);
        for (Player* player : players)
        {
            if (player->HasAura(SPELL_WEAKENED_RESOLVE))
                continue;

            Close(player);
            break;
        }
    }

private:
    void Close(Player* actor)
    {
        _closing = true;

        DoCastAOE(SPELL_COLLAPSING_RIFT, true);
        me->AddAura(SPELL_WEAKENED_RESOLVE, actor);
        DoCastSelf(SPELL_RIFT_OF_CORRUPTION_CLOSE, true);
        me->RemoveAurasDueToSpell(SPELL_UNSTABLE_CORRUPTION_RIFT);

        me->DespawnOrUnsummon(500ms);
    }

    uint32 _checkCloseTimer;
    bool _closing;
};

// 73598 - Lady Jaina Proudmoore (after the Sha of Pride)
struct npc_sha_of_pride_jaina_proudmoore : public ScriptedAI
{
    npc_sha_of_pride_jaina_proudmoore(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SHA_OF_PRIDE_JAINA)
            return;

        _events.Reset();
        _events.ScheduleEvent(EVENT_OUTRO_1, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_OUTRO_1:
                    Talk(SAY_JAINA_OUTRO_1);
                    _events.ScheduleEvent(EVENT_OUTRO_2, 14s);
                    break;
                case EVENT_OUTRO_2:
                    Talk(SAY_JAINA_OUTRO_2);
                    _events.ScheduleEvent(EVENT_OUTRO_3, 6s);
                    break;
                case EVENT_OUTRO_3:
                    Talk(SAY_JAINA_OUTRO_3);
                    _events.ScheduleEvent(EVENT_OUTRO_4, 13s);
                    break;
                case EVENT_OUTRO_4:
                    Talk(SAY_JAINA_OUTRO_4);
                    _events.ScheduleEvent(EVENT_OUTRO_PORTAL, 18s);
                    break;
                case EVENT_OUTRO_PORTAL:
                    me->SummonCreature(NPC_PORTAL_TO_ORGRIMMAR_1, JainaPortalPos);
                    me->GetMotionMaster()->MovePoint(0, JainaNearPortalPos);
                    if (_instance && _instance->GetData(DATA_TEAM_IN_INSTANCE) == ALLIANCE)
                        _events.ScheduleEvent(EVENT_OUTRO_5, 1ms);
                    break;
                case EVENT_OUTRO_5:
                    Talk(SAY_JAINA_OUTRO_5);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 73605 - Lor'themar Theron (after the Sha of Pride)
struct npc_sha_of_pride_lorthemar_theron : public ScriptedAI
{
    npc_sha_of_pride_lorthemar_theron(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SHA_OF_PRIDE_LORTHEMAR)
            return;

        _events.Reset();
        _events.ScheduleEvent(EVENT_OUTRO_1, 11s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_OUTRO_1:
                    Talk(SAY_LORTHEMAR_OUTRO_1);
                    _events.ScheduleEvent(EVENT_OUTRO_2, 6s);
                    break;
                case EVENT_OUTRO_2:
                    Talk(SAY_LORTHEMAR_OUTRO_2);
                    _events.ScheduleEvent(EVENT_OUTRO_3, 11s);
                    break;
                case EVENT_OUTRO_3:
                    Talk(SAY_LORTHEMAR_OUTRO_3);
                    _events.ScheduleEvent(EVENT_OUTRO_4, 18s);
                    break;
                case EVENT_OUTRO_4:
                    Talk(SAY_LORTHEMAR_OUTRO_4);
                    _events.ScheduleEvent(EVENT_OUTRO_PORTAL, 5s);
                    break;
                case EVENT_OUTRO_PORTAL:
                    me->SummonCreature(NPC_PORTAL_TO_ORGRIMMAR_1, LorthemarPortalPos);
                    me->GetMotionMaster()->MovePoint(0, LorthemarNearPortalPos);
                    if (_instance && _instance->GetData(DATA_TEAM_IN_INSTANCE) == HORDE)
                        _events.ScheduleEvent(EVENT_OUTRO_5, 1ms);
                    break;
                case EVENT_OUTRO_5:
                    Talk(SAY_LORTHEMAR_OUTRO_5);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 73535, 73536 - Portal to Orgrimmar
struct npc_sha_of_pride_portal_to_orgrimmar : public ScriptedAI
{
    npc_sha_of_pride_portal_to_orgrimmar(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        me->SetDisplayId(51795);
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);

        if (!_instance)
            return true;

        uint32 team = _instance->GetData(DATA_TEAM_IN_INSTANCE);
        if (team == ALLIANCE)
            player->NearTeleportTo(GalakrasAlliancePos);
        else if (team == HORDE)
            player->NearTeleportTo(GalakrasHordePos);

        _instance->SetData(DATA_FIRST_GALAKRAS_INTRO, DONE);
        return true;
    }

private:
    InstanceScript* _instance;
};

// 221750-221761 - Shadow Prison floor traps
struct go_sha_of_pride_shadow_prison_trap : public GameObjectAI
{
    go_sha_of_pride_shadow_prison_trap(GameObject* go) : GameObjectAI(go), _playersTimer(2000) { }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_TRAPPED_PLAYER)
            _trappedPlayerGuid = guid;
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetGoState() != GO_STATE_READY)
            return;

        if (_playersTimer > diff)
        {
            _playersTimer -= diff;
            return;
        }

        _playersTimer = 1000;

        // Two free players standing on the armed trap release the prisoner.
        if (CountPlayersOnTrap() < 2)
            return;

        if (Creature* sha = GetShaOfPride(me))
            if (sha->IsAIEnabled())
                sha->AI()->SetGUID(_trappedPlayerGuid, DATA_TRAP_DEACTIVATED);
    }

private:
    uint32 CountPlayersOnTrap() const
    {
        uint32 prisonSpell = GetPrisonSpellForTrapEntry(me->GetEntry());
        if (!prisonSpell)
            return 0;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 8.1f);

        uint32 count = 0;
        for (Player* player : players)
        {
            float dist = me->GetDistance2d(player);
            if (dist < 4.5f || dist > 8.1f || player->HasAura(prisonSpell))
                continue;

            ++count;
        }

        return count;
    }

    uint32 _playersTimer;
    ObjectGuid _trappedPlayerGuid;
};

// 149207 - Corrupted Touch
class spell_sha_of_pride_corrupted_touch : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_CORRUPTED_TOUCH_DMG, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_of_pride_corrupted_touch::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 144400 - Swelling Pride
class spell_sha_of_pride_swelling_pride : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BURSTING_PRIDE, SPELL_PROJECTION_MARK, SPELL_PROJECTION_VISUAL, SPELL_PROJECTION_MISSILE,
            SPELL_AURA_OF_PRIDE, SPELL_OVERCOME, SPELL_OVERCOME_CHARM });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        int32 pride = target->GetPower(POWER_ALTERNATE_POWER);
        if (pride >= 25 && pride < 50)
            caster->CastSpell(target, SPELL_BURSTING_PRIDE, true);
        else if (pride >= 50 && pride < 75)
        {
            // The player has to run to the marked spot before the missile lands there.
            Position dest = target->GetFirstCollisionPosition(frand(10.0f, 15.0f), frand(0.0f, 2.0f * float(M_PI)));
            dest.m_positionZ = target->GetPositionZ();

            caster->AddAura(SPELL_PROJECTION_MARK, target);
            caster->CastSpell(dest, SPELL_PROJECTION_VISUAL, true);
            target->CastSpell(dest, SPELL_PROJECTION_MISSILE, true);
        }
        else if (pride >= 75 && pride < PRIDE_MAX)
            caster->CastSpell(target, SPELL_AURA_OF_PRIDE, true);
        else if (pride >= PRIDE_MAX && target->HasAura(SPELL_OVERCOME))
            caster->CastSpell(target, SPELL_OVERCOME_CHARM, true);

        TryIncreasePrideOnUnit(target, PRIDE_DEFAULT_INCREASE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_of_pride_swelling_pride::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 144351 - Mark of Arrogance
class spell_sha_of_pride_mark_of_arrogance : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 count = GetCaster()->GetMap()->Is25ManRaid() ? MARK_OF_ARROGANCE_COUNT_25 : MARK_OF_ARROGANCE_COUNT_10;
        Trinity::Containers::RandomResize(targets, count);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_pride_mark_of_arrogance::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_sha_of_pride_mark_of_arrogance_aura : public AuraScript
{
    void HandleDispel(DispelInfo* dispelInfo)
    {
        if (WorldObject* dispeller = dispelInfo->GetDispeller())
            if (Unit* unit = dispeller->ToUnit())
                TryIncreasePrideOnUnit(unit, PRIDE_DEFAULT_INCREASE);
    }

    void Register() override
    {
        AfterDispel += AuraDispelFn(spell_sha_of_pride_mark_of_arrogance_aura::HandleDispel);
    }
};

// 144911 - Bursting Pride, 145320 - Projection, 146818 - Aura of Pride, 144379 - Mocking Blast, 144788 - Self-Reflection,
// 144615 - Corrupted Prison, 144836 - Unleashed, 147198 - Unstable Corruption, 147388 - Collapsing Rift
class spell_sha_of_pride_add_pride : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        TryIncreasePrideOnUnit(GetHitUnit(), PRIDE_DEFAULT_INCREASE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_of_pride_add_pride::HandleHit, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 145066 - Projection
class spell_sha_of_pride_projection_missile : public SpellScript
{
    void HandleHit(SpellEffIndex effIndex)
    {
        // The triggered spell (145324) does not exist in the 7.3.5 data
        PreventHitDefaultEffect(effIndex);

        WorldLocation const* dest = GetHitDest();
        if (!dest)
            return;

        // The marked player standing on the landing spot defuses it
        bool doDamage = true;
        if (Unit* markedPlayer = GetOriginalCaster())
            if (dest->GetExactDist2d(markedPlayer) < 4.0f)
                doDamage = false;

        if (Creature* sha = GetShaOfPride(GetCaster()))
            sha->CastSpell(*dest, doDamage ? SPELL_PROJECTION_DMG : SPELL_PROJECTION_EXPLODE, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_sha_of_pride_projection_missile::HandleHit, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 144343 - Pride
class spell_sha_of_pride_pride : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (target->GetPower(POWER_ALTERNATE_POWER) >= PRIDE_MAX && !target->HasAura(SPELL_OVERCOME))
            caster->AddAura(SPELL_OVERCOME, target);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_pride_pride::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 144358 - Wounded Pride
class spell_sha_of_pride_wounded_pride : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* attacker = eventInfo.GetActor();
        if (!attacker || attacker->GetEntry() != NPC_SHA_OF_PRIDE)
            return;

        TryIncreasePrideOnUnit(GetTarget(), PRIDE_DEFAULT_INCREASE);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_of_pride_wounded_pride::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 144370 - Last Word
class spell_sha_of_pride_last_word : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();

        std::list<Player*> players;
        GetCaster()->GetPlayerListInGrid(players, 100.0f);
        players.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));

        for (Player* player : players)
        {
            if (targets.size() >= 2)
                break;

            targets.push_back(player);
        }
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        TryIncreasePrideOnUnit(GetHitUnit(), PRIDE_DEFAULT_INCREASE);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_of_pride_last_word::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_of_pride_last_word::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 144800 - Self-Reflection
class spell_sha_of_pride_self_reflection : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _targets.clear();

        Creature* owner = GetTarget()->ToCreature();
        if (!owner || !owner->IsAIEnabled())
            return;

        // The players with the most pride get a Reflection on them, one per tick
        std::list<Unit*> players;
        owner->AI()->SelectTargetList(players, 25, SelectTargetMethod::Random, 0, 0.0f, true);
        players.sort([](Unit const* a, Unit const* b)
        {
            return a->GetPower(POWER_ALTERNATE_POWER) > b->GetPower(POWER_ALTERNATE_POWER);
        });

        for (Unit* player : players)
        {
            if (_targets.size() >= SELF_REFLECTION_COUNT)
                break;

            _targets.push_back(player->GetGUID());
        }
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (_targets.empty())
            return;

        ObjectGuid targetGuid = _targets.front();
        _targets.erase(_targets.begin());

        Unit* owner = GetTarget();
        if (Unit* target = ObjectAccessor::GetUnit(*owner, targetGuid))
            owner->SummonCreature(NPC_REFLECTION, target->GetPosition());
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_sha_of_pride_self_reflection::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_pride_self_reflection::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    GuidVector _targets;
};

// 144574, 144636, 144683, 144684 - Corrupted Prison
class spell_sha_of_pride_corrupted_prison_periodic : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        TryIncreasePrideOnUnit(GetTarget(), PRIDE_DEFAULT_INCREASE);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_pride_corrupted_prison_periodic::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 144832 - Unleashed (the instakill effect targets Norushen)
class spell_sha_of_pride_unleashed : public SpellScript
{
    void HandleHit(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Creature* norushen = GetHitCreature();
        if (norushen && norushen->GetEntry() == NPC_NORUSHEN_1 && norushen->IsAIEnabled())
            norushen->AI()->DoAction(ACTION_UNLEASHED);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_of_pride_unleashed::HandleHit, EFFECT_0, SPELL_EFFECT_INSTAKILL);
    }
};

// 146595 - Gift of the Titans
class spell_sha_of_pride_gift_of_the_titans : public SpellScript
{
    // The targets are picked here; the two trigger effects would otherwise fire with no usable target.
    void PreventTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void HandleCast()
    {
        Unit* caster = GetCaster();

        std::list<Player*> players;
        caster->GetPlayerListInGrid(players, 100.0f);
        players.remove_if(Trinity::UnitAuraCheck(true, SPELL_OVERCOME));

        uint32 count = caster->GetMap()->Is25ManRaid() ? GIFT_OF_THE_TITANS_COUNT_25 : GIFT_OF_THE_TITANS_COUNT_10;
        Trinity::Containers::RandomResize(players, count);

        for (Player* player : players)
            caster->AddAura(SPELL_GIFT_OF_THE_TITANS_1, player);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_of_pride_gift_of_the_titans::PreventTrigger, EFFECT_ALL, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_sha_of_pride_gift_of_the_titans::PreventTrigger, EFFECT_ALL, SPELL_EFFECT_TRIGGER_SPELL);
        OnCast += SpellCastFn(spell_sha_of_pride_gift_of_the_titans::HandleCast);
    }
};

// 144359 - Gift of the Titans
class spell_sha_of_pride_gift_of_the_titans_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();

        // Enough Gift holders stacked together get Power of the Titans
        std::list<Player*> players;
        target->GetPlayerListInGrid(players, 8.0f);
        players.remove_if(Trinity::UnitAuraCheck(false, SPELL_GIFT_OF_THE_TITANS_1));

        uint32 needed = target->GetMap()->Is25ManRaid() ? POWER_OF_THE_TITANS_NEEDED_25 : POWER_OF_THE_TITANS_NEEDED_10;
        if (players.size() >= needed)
        {
            if (!target->HasAura(SPELL_POWER_OF_THE_TITANS))
                target->AddAura(SPELL_POWER_OF_THE_TITANS, target);
        }
        else
            target->RemoveAurasDueToSpell(SPELL_POWER_OF_THE_TITANS);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_pride_gift_of_the_titans_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 147183 - Unstable Corruption (heroic, on the boss)
class spell_sha_of_pride_unstable_corruption : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->SummonCreature(NPC_RIFT_OF_CORRUPTION, Trinity::Containers::SelectRandomContainerElement(RiftOfCorruptionPos));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_pride_unstable_corruption::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 147389 - Unstable Corruption (on the Rift of Corruption)
class spell_sha_of_pride_unstable_corruption_rift : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // The triggered spell (147390) does not exist in the 7.3.5 data
        PreventDefaultAction();

        Unit* rift = GetTarget();
        TempSummon* summon = rift->ToTempSummon();
        if (!summon)
            return;

        Creature* sha = summon->GetSummonerCreatureBase();
        if (!sha || !sha->IsAIEnabled())
            return;

        if (Unit* target = sha->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            rift->CastSpell(target, SPELL_UNSTABLE_CORRUPTION_MISSILE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_of_pride_unstable_corruption_rift::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_boss_sha_of_pride()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_sha_of_pride);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_norushen);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_lingering_corruption);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_manifestation_of_pride);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_reflection);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_rift_of_corruption);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_jaina_proudmoore);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_lorthemar_theron);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sha_of_pride_portal_to_orgrimmar);
    RegisterSiegeOfOrgrimmarGameObjectAI(go_sha_of_pride_shadow_prison_trap);

    RegisterSpellScript(spell_sha_of_pride_corrupted_touch);
    RegisterSpellScript(spell_sha_of_pride_swelling_pride);
    RegisterSpellAndAuraScriptPair(spell_sha_of_pride_mark_of_arrogance, spell_sha_of_pride_mark_of_arrogance_aura);
    RegisterSpellScript(spell_sha_of_pride_add_pride);
    RegisterSpellScript(spell_sha_of_pride_projection_missile);
    RegisterSpellScript(spell_sha_of_pride_pride);
    RegisterSpellScript(spell_sha_of_pride_wounded_pride);
    RegisterSpellScript(spell_sha_of_pride_last_word);
    RegisterSpellScript(spell_sha_of_pride_self_reflection);
    RegisterSpellScript(spell_sha_of_pride_corrupted_prison_periodic);
    RegisterSpellScript(spell_sha_of_pride_unleashed);
    RegisterSpellScript(spell_sha_of_pride_gift_of_the_titans);
    RegisterSpellScript(spell_sha_of_pride_gift_of_the_titans_aura);
    RegisterSpellScript(spell_sha_of_pride_unstable_corruption);
    RegisterSpellScript(spell_sha_of_pride_unstable_corruption_rift);
}
